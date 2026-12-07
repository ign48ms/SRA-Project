import catalogue.CatalogueService;
import catalogue.CatalogueServiceHelper;
import catalogue.Product;
import catalogue.ProductNotFound;
import org.omg.CORBA.ORB;
import org.omg.CosNaming.NameComponent;
import org.omg.CosNaming.NamingContextExt;
import org.omg.CosNaming.NamingContextExtHelper;

public class Client {
    public static void main(String[] args) throws Exception {
        ORB orb = ORB.init(args, null);

        // Le service de nommage permet au client de retrouver le service par son nom logique.
        org.omg.CORBA.Object namingService = orb.resolve_initial_references("NameService");
        NamingContextExt namingContext = NamingContextExtHelper.narrow(namingService);
        NameComponent[] serviceName = namingContext.to_name("CatalogueService");
        org.omg.CORBA.Object objectReference = namingContext.resolve(serviceName);

        // narrow convertit la référence générique vers l'interface CatalogueService attendue.
        CatalogueService service = CatalogueServiceHelper.narrow(objectReference);
        // Le stub généré est le proxy client : ses appels sont transmis au servant du serveur.

        Product[] products = service.listProducts();
        System.out.println("=== Catalogue (" + products.length + " produit(s)) ===");
        int displayedCount = Math.min(products.length, 5);
        for (int index = 0; index < displayedCount; index++) {
            printProduct(products[index]);
        }

        System.out.println("\n=== Recherche par identifiant ===");
        printProductById(service, 1);
        printProductById(service, 9999);

        Product[] matches = service.searchProducts("règle");
        System.out.println("\n=== Recherche du nom contenant « règle » ("
                + matches.length + " résultat(s)) ===");
        for (Product match : matches) {
            printProduct(match);
        }

        System.out.println("\n=== Test de modification du stock en mémoire ===");
        service.setStock(1, false);
        Product updatedProduct = service.getProduct(1);
        System.out.println("Stock du produit 1 après désactivation : "
                + (updatedProduct.inStock ? "oui" : "non"));

        service.setStock(1, true);
        System.out.println("Stock du produit 1 restauré à oui.");

        try {
            service.setStock(9999, true);
        } catch (ProductNotFound exception) {
            System.out.println("Modification du produit 9999 : " + exception.message);
        }
    }

    private static void printProductById(CatalogueService service, int id) {
        try {
            Product product = service.getProduct(id);
            System.out.println("Produit " + id + " :");
            printProduct(product);
        } catch (ProductNotFound exception) {
            System.out.println("Produit " + id + " : " + exception.message);
        }
    }

    private static void printProduct(Product product) {
        System.out.println("  #" + product.id + " " + product.name + " (" + product.slug + ")");
        System.out.println("     " + product.price + " DA | Stock : "
                + (product.inStock ? "oui" : "non"));
        System.out.println("     Catégorie : " + product.categoryName
                + " | Marque : " + product.brandName);
    }
}
