import catalogue.CatalogueService;
import catalogue.CatalogueServiceHelper;
import catalogue.Product;
import com.google.gson.JsonArray;
import com.google.gson.JsonObject;
import com.sun.net.httpserver.HttpExchange;
import com.sun.net.httpserver.HttpHandler;
import com.sun.net.httpserver.HttpServer;

import java.io.IOException;
import java.io.OutputStream;
import java.io.UnsupportedEncodingException;
import java.net.InetSocketAddress;
import java.net.URI;
import java.net.URLDecoder;
import java.nio.charset.StandardCharsets;

import org.omg.CORBA.ORB;
import org.omg.CORBA.SystemException;
import org.omg.CosNaming.NamingContextExt;
import org.omg.CosNaming.NamingContextExtHelper;

public class CorbaHttpGateway {
    private static final String CONTEXT_PATH = "/corba-api/products";
    private static final int HTTP_PORT = 8081;

    public static void main(String[] args) throws Exception {
        ORB orb = ORB.init(args, null);
        HttpServer httpServer = null;

        try {
            // La passerelle est un client CORBA distinct : ses appels vers le service passent par IIOP.
            org.omg.CORBA.Object namingService = orb.resolve_initial_references("NameService");
            NamingContextExt namingContext = NamingContextExtHelper.narrow(namingService);
            org.omg.CORBA.Object serviceObject =
                    namingContext.resolve(namingContext.to_name("CatalogueService"));
            CatalogueService service = CatalogueServiceHelper.narrow(serviceObject);

            if (service == null) {
                throw new IllegalStateException("Le service CatalogueService est introuvable.");
            }

            httpServer = HttpServer.create(new InetSocketAddress("127.0.0.1", HTTP_PORT), 0);
            httpServer.createContext(CONTEXT_PATH, new ProductHandler(service));
            httpServer.start();

            final HttpServer runningHttpServer = httpServer;
            final ORB runningOrb = orb;
            Runtime.getRuntime().addShutdownHook(new Thread(new Runnable() {
                @Override
                public void run() {
                    runningHttpServer.stop(0);
                    runningOrb.shutdown(false);
                    runningOrb.destroy();
                }
            }, "corba-http-gateway-shutdown"));

            System.out.println("Passerelle HTTP prête sur http://localhost:"
                    + HTTP_PORT + CONTEXT_PATH);
        } catch (Exception exception) {
            if (httpServer != null) {
                httpServer.stop(0);
            }
            orb.destroy();
            throw exception;
        }
    }

    private static final class ProductHandler implements HttpHandler {
        private final CatalogueService service;

        private ProductHandler(CatalogueService service) {
            this.service = service;
        }

        @Override
        public void handle(HttpExchange exchange) throws IOException {
            try {
                if (!"GET".equals(exchange.getRequestMethod())) {
                    exchange.getResponseHeaders().set("Allow", "GET");
                    sendError(exchange, 405, "METHOD_NOT_ALLOWED",
                            "Seule la méthode GET est autorisée.");
                    return;
                }

                if (!CONTEXT_PATH.equals(exchange.getRequestURI().getPath())) {
                    sendError(exchange, 404, "NOT_FOUND", "Route introuvable.");
                    return;
                }

                final String query;
                try {
                    query = getSearchQuery(exchange.getRequestURI());
                } catch (IllegalArgumentException exception) {
                    sendError(exchange, 400, "INVALID_QUERY",
                            "La recherche contient un encodage invalide.");
                    return;
                }

                Product[] products;
                try {
                    products = query == null
                            ? service.listProducts()
                            : service.searchProducts(query);
                } catch (SystemException exception) {
                    System.err.println("Erreur CORBA dans la passerelle : "
                            + exception.getMessage());
                    sendError(exchange, 503, "CORBA_UNAVAILABLE",
                            "Le service CORBA est momentanément indisponible.");
                    return;
                }

                sendProducts(exchange, products);
            } finally {
                exchange.close();
            }
        }

        private static String getSearchQuery(URI requestUri) {
            String rawQuery = requestUri.getRawQuery();
            if (rawQuery == null || rawQuery.isEmpty()) {
                return null;
            }

            String[] parameters = rawQuery.split("&");
            for (String parameter : parameters) {
                int separator = parameter.indexOf('=');
                String rawName = separator < 0 ? parameter : parameter.substring(0, separator);
                String name = decodeQueryPart(rawName);
                if ("q".equals(name)) {
                    String rawValue = separator < 0 ? "" : parameter.substring(separator + 1);
                    return decodeQueryPart(rawValue).trim();
                }
            }
            return null;
        }

        private static String decodeQueryPart(String value) {
            try {
                return URLDecoder.decode(value, "UTF-8");
            } catch (UnsupportedEncodingException exception) {
                throw new IllegalStateException("UTF-8 n'est pas disponible dans cette JVM.", exception);
            }
        }

        private static void sendProducts(HttpExchange exchange, Product[] products)
                throws IOException {
            JsonArray data = new JsonArray();
            for (Product product : products) {
                JsonObject item = new JsonObject();
                item.addProperty("id", product.id);
                item.addProperty("name", product.name);
                item.addProperty("slug", product.slug);
                item.addProperty("price", product.price);
                item.addProperty("inStock", product.inStock);
                item.addProperty("categoryName", product.categoryName);
                item.addProperty("brandName", product.brandName);
                data.add(item);
            }

            JsonObject meta = new JsonObject();
            meta.addProperty("total", products.length);
            JsonObject response = new JsonObject();
            response.add("data", data);
            response.add("meta", meta);
            sendJson(exchange, 200, response);
        }

        private static void sendError(
                HttpExchange exchange, int status, String code, String message)
                throws IOException {
            JsonObject error = new JsonObject();
            error.addProperty("code", code);
            error.addProperty("message", message);
            JsonObject response = new JsonObject();
            response.add("error", error);
            sendJson(exchange, status, response);
        }

        private static void sendJson(
                HttpExchange exchange, int status, JsonObject response)
                throws IOException {
            byte[] body = response.toString().getBytes(StandardCharsets.UTF_8);
            exchange.getResponseHeaders().set(
                    "Content-Type", "application/json; charset=utf-8");
            exchange.getResponseHeaders().set("Cache-Control", "no-store");
            exchange.sendResponseHeaders(status, body.length);
            try (OutputStream output = exchange.getResponseBody()) {
                output.write(body);
            }
        }
    }
}
