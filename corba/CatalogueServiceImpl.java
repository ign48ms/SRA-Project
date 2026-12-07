import catalogue.CatalogueServicePOA;
import catalogue.Product;
import catalogue.ProductNotFound;
import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

// Un servant est l'objet Java côté serveur qui implémente les opérations définies par l'IDL.
public class CatalogueServiceImpl extends CatalogueServicePOA {
    private static final String API_URL = "http://localhost:3000/api/products";
    private final Map<Integer, Boolean> stockOverrides = new HashMap<Integer, Boolean>();

    @Override
    public Product[] listProducts() {
        logOperation("listProducts()");
        List<Product> products = fetchAllProducts();
        return products.toArray(new Product[products.size()]);
    }

    @Override
    public Product getProduct(int id) throws ProductNotFound {
        logOperation("getProduct(" + id + ")");
        for (Product product : fetchAllProducts()) {
            if (product.id == id) {
                return product;
            }
        }

        throw new ProductNotFound("Produit introuvable (id : " + id + ").");
    }

    @Override
    public Product[] searchProducts(String query) {
        logOperation("searchProducts(\"" + query + "\")");
        if (query == null) {
            throw new IllegalArgumentException("La recherche ne peut pas être nulle.");
        }

        String normalizedQuery = query.toLowerCase(Locale.ROOT);
        List<Product> matches = new ArrayList<Product>();
        for (Product product : fetchAllProducts()) {
            if (product.name.toLowerCase(Locale.ROOT).contains(normalizedQuery)) {
                matches.add(product);
            }
        }
        return matches.toArray(new Product[matches.size()]);
    }

    @Override
    public void setStock(int id, boolean inStock) throws ProductNotFound {
        logOperation("setStock(" + id + ", " + inStock + ")");
        for (Product product : fetchAllProducts()) {
            if (product.id == id) {
                synchronized (stockOverrides) {
                    stockOverrides.put(Integer.valueOf(id), Boolean.valueOf(inStock));
                }
                return;
            }
        }

        throw new ProductNotFound("Produit introuvable (id : " + id + ").");
    }

    private void logOperation(String operation) {
        String timestamp = new SimpleDateFormat("HH:mm:ss").format(new Date());
        System.out.println("[" + timestamp + "] " + operation + " appelé");
    }

    private List<Product> fetchAllProducts() {
        List<Product> products = new ArrayList<Product>();
        int page = 1;

        while (true) {
            JsonObject response = getPage(page);
            JsonElement dataElement = response.get("data");
            if (dataElement == null || !dataElement.isJsonArray()) {
                throw new IllegalStateException("Réponse API invalide : tableau « data » absent.");
            }
            JsonArray data = dataElement.getAsJsonArray();
            for (JsonElement element : data) {
                products.add(applyStockOverride(toProduct(element.getAsJsonObject())));
            }

            int totalPages = requiredObject(response, "meta")
                    .get("totalPages").getAsInt();
            if (page >= totalPages) {
                return products;
            }
            page++;
        }
    }

    private JsonObject getPage(int page) {
        HttpURLConnection connection = null;
        try {
            URL url = new URL(API_URL + "?page=" + page);
            connection = (HttpURLConnection) url.openConnection();
            connection.setRequestMethod("GET");
            connection.setConnectTimeout(5000);
            connection.setReadTimeout(10000);

            int status = connection.getResponseCode();
            if (status != HttpURLConnection.HTTP_OK) {
                throw new IOException("L'API catalogue a répondu avec le statut HTTP " + status + ".");
            }

            StringBuilder body = new StringBuilder();
            InputStream input = connection.getInputStream();
            try (BufferedReader reader = new BufferedReader(
                    new InputStreamReader(input, StandardCharsets.UTF_8))) {
                char[] buffer = new char[2048];
                int length;
                while ((length = reader.read(buffer)) != -1) {
                    body.append(buffer, 0, length);
                }
            }
            return new JsonParser().parse(body.toString()).getAsJsonObject();
        } catch (IOException exception) {
            throw new IllegalStateException("Impossible de lire l'API catalogue : "
                    + exception.getMessage(), exception);
        } finally {
            if (connection != null) {
                connection.disconnect();
            }
        }
    }

    private Product applyStockOverride(Product product) {
        synchronized (stockOverrides) {
            Boolean inStock = stockOverrides.get(Integer.valueOf(product.id));
            if (inStock != null) {
                product.inStock = inStock.booleanValue();
            }
        }
        return product;
    }

    private Product toProduct(JsonObject json) {
        JsonObject category = requiredObject(json, "category");
        JsonObject brand = requiredObject(json, "brand");
        return new Product(
                json.get("id").getAsInt(),
                json.get("name").getAsString(),
                json.get("slug").getAsString(),
                json.get("price").getAsInt(),
                json.get("inStock").getAsBoolean(),
                category.get("name").getAsString(),
                brand.get("name").getAsString());
    }

    private JsonObject requiredObject(JsonObject parent, String property) {
        JsonElement element = parent.get(property);
        if (element == null || !element.isJsonObject()) {
            throw new IllegalStateException("Réponse API invalide : objet « " + property + " » absent.");
        }
        return element.getAsJsonObject();
    }
}
