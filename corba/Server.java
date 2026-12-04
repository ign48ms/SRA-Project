import catalogue.CatalogueService;
import catalogue.CatalogueServiceHelper;
import org.omg.CORBA.ORB;
import org.omg.CosNaming.NameComponent;
import org.omg.CosNaming.NamingContextExt;
import org.omg.CosNaming.NamingContextExtHelper;
import org.omg.PortableServer.POA;
import org.omg.PortableServer.POAHelper;
import org.omg.PortableServer.POAManager;

public class Server {
    public static void main(String[] args) throws Exception {
        ORB orb = ORB.init(args, null);

        // Le POA (Portable Object Adapter) relie les objets CORBA aux servants Java.
        POA rootPoa = POAHelper.narrow(orb.resolve_initial_references("RootPOA"));

        // Le POAManager contrôle l'état des POA ; l'activer autorise le traitement des requêtes.
        POAManager poaManager = rootPoa.the_POAManager();
        poaManager.activate();

        // Le squelette CatalogueServicePOA, généré depuis l'IDL, reçoit les appels et les transmet au servant.
        CatalogueServiceImpl servant = new CatalogueServiceImpl();
        org.omg.CORBA.Object objectReference = rootPoa.servant_to_reference(servant);

        // La référence CORBA est un IOR (Interoperable Object Reference) utilisable pour joindre le service.
        CatalogueService serviceReference = CatalogueServiceHelper.narrow(objectReference);

        // Le service de nommage associe un nom lisible à la référence CORBA du service.
        org.omg.CORBA.Object namingService = orb.resolve_initial_references("NameService");
        NamingContextExt namingContext = NamingContextExtHelper.narrow(namingService);
        NameComponent[] serviceName = namingContext.to_name("CatalogueService");
        namingContext.rebind(serviceName, serviceReference);

        System.out.println("Server ready");
        orb.run();
    }
}
