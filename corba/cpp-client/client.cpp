#include "Catalogue.hh"
#include <omniORB4/Naming.hh>
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Options {
    std::string host;
    std::string port;
    std::string name;
    std::string command;
    std::vector<std::string> arguments;
    bool showHelp;

    Options()
        : host("localhost"),
          port("1050"),
          name("CatalogueService"),
          command("demo"),
          showHelp(false) {}
};

class RemoteCallTimer {
public:
    RemoteCallTimer(const std::string& operation, std::size_t& callCount)
        : operation_(operation),
          callCount_(callCount),
          start_(std::chrono::steady_clock::now()) {
        ++callCount_;
    }

    ~RemoteCallTimer() {
        const std::chrono::duration<double, std::milli> elapsed =
            std::chrono::steady_clock::now() - start_;
        std::cout << "[CORBA] " << operation_ << " : "
                  << std::fixed << std::setprecision(2) << elapsed.count()
                  << " ms" << std::endl;
    }

private:
    std::string operation_;
    std::size_t& callCount_;
    std::chrono::steady_clock::time_point start_;
};

std::string toUtf8(const wchar_t* value) {
    if (value == NULL || *value == L'\0') {
        return std::string();
    }

    const int wideLength = static_cast<int>(wcslen(value));
    const int byteCount = WideCharToMultiByte(
        CP_UTF8, 0, value, wideLength, NULL, 0, NULL, NULL);
    if (byteCount <= 0) {
        throw std::runtime_error("Impossible de convertir un argument en UTF-8.");
    }

    std::string result(static_cast<std::size_t>(byteCount), '\0');
    if (WideCharToMultiByte(
            CP_UTF8, 0, value, wideLength,
            &result[0], byteCount, NULL, NULL) != byteCount) {
        throw std::runtime_error("La conversion UTF-8 d'un argument a echoue.");
    }
    return result;
}

std::size_t utf8Length(const std::string& value) {
    std::size_t characters = 0;
    for (std::size_t index = 0; index < value.size(); ++index) {
        const unsigned char byte = static_cast<unsigned char>(value[index]);
        if ((byte & 0xC0) != 0x80) {
            ++characters;
        }
    }
    return characters;
}

std::string truncateUtf8(const std::string& value, std::size_t maxCharacters) {
    if (utf8Length(value) <= maxCharacters) {
        return value;
    }

    const std::size_t suffixLength = std::min<std::size_t>(3, maxCharacters);
    const std::size_t contentLimit = maxCharacters - suffixLength;
    std::size_t index = 0;
    std::size_t characters = 0;
    while (index < value.size() && characters < contentLimit) {
        const unsigned char byte = static_cast<unsigned char>(value[index]);
        std::size_t sequenceLength = 1;
        if ((byte & 0xE0) == 0xC0) {
            sequenceLength = 2;
        } else if ((byte & 0xF0) == 0xE0) {
            sequenceLength = 3;
        } else if ((byte & 0xF8) == 0xF0) {
            sequenceLength = 4;
        }
        index += sequenceLength;
        ++characters;
    }

    return value.substr(0, index) + std::string(suffixLength, '.');
}

std::string padRight(const std::string& value, std::size_t width) {
    const std::size_t length = utf8Length(value);
    if (length >= width) {
        return value;
    }
    return value + std::string(width - length, ' ');
}

void printUsage() {
    std::cout
        << "Utilisation : cpp-client [--host HOTE] [--port PORT] [--name NOM] "
        << "[demo|list|get ID|search TEXTE|set-stock ID true|false]\n"
        << "  demo                 Lance la demonstration complete (commande par defaut)\n"
        << "  list                 Affiche le nombre et les cinq premiers produits\n"
        << "  get ID               Affiche un produit par son identifiant\n"
        << "  search TEXTE         Recherche dans les noms de produits\n"
        << "  set-stock ID BOOL    Modifie le stock en memoire du serveur\n";
}

bool parsePositiveInteger(const std::string& value, long& result) {
    char* end = NULL;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (value.empty() || end == value.c_str() || *end != '\0'
            || parsed < 1 || parsed > 2147483647L) {
        return false;
    }
    result = parsed;
    return true;
}

Options parseOptions(const std::vector<std::string>& arguments) {
    Options options;
    bool commandSet = false;

    for (std::size_t index = 0; index < arguments.size(); ++index) {
        const std::string& argument = arguments[index];
        if (argument == "--help" || argument == "-h") {
            options.showHelp = true;
            continue;
        }

        if (argument == "--host" || argument == "--port" || argument == "--name") {
            if (index + 1 >= arguments.size()) {
                throw std::invalid_argument("Une option reseau n'a pas de valeur.");
            }
            const std::string& value = arguments[++index];
            if (argument == "--host") {
                options.host = value;
            } else if (argument == "--port") {
                options.port = value;
            } else {
                options.name = value;
            }
            continue;
        }

        if (argument.compare(0, 2, "--") == 0) {
            throw std::invalid_argument("Option inconnue : " + argument);
        }

        if (!commandSet) {
            options.command = argument;
            commandSet = true;
        } else {
            options.arguments.push_back(argument);
        }
    }

    if (options.host.empty() || options.name.empty()) {
        throw std::invalid_argument("L'hote et le nom du service ne peuvent pas etre vides.");
    }

    long portNumber = 0;
    if (!parsePositiveInteger(options.port, portNumber) || portNumber > 65535) {
        throw std::invalid_argument("Le port doit etre un entier entre 1 et 65535.");
    }

    return options;
}

void printProduct(const catalogue::Product& product) {
    std::cout << "  #" << product.id << " " << product.name.in()
              << " (" << product.slug.in() << ")\n"
              << "     " << product.price << " DA | Stock : "
              << (product.inStock ? "oui" : "non") << "\n"
              << "     Categorie : " << product.categoryName.in()
              << " | Marque : " << product.brandName.in() << std::endl;
}

void printProductTable(const catalogue::ProductList& products, std::size_t count) {
    const std::size_t rowCount = std::min<std::size_t>(
        static_cast<std::size_t>(products.length()), count);

    std::cout << padRight("ID", 5) << " | "
              << padRight("Nom", 40) << " | "
              << padRight("Prix", 10) << " | "
              << padRight("Stock", 7) << " | "
              << padRight("Categorie", 26) << " | Marque" << std::endl;
    std::cout << std::string(109, '-') << std::endl;

    for (std::size_t index = 0; index < rowCount; ++index) {
        const catalogue::Product& product = products[static_cast<CORBA::ULong>(index)];
        const std::string price = std::to_string(product.price) + " DA";
        const std::string stock = product.inStock ? "oui" : "non";
        std::cout << padRight(std::to_string(product.id), 5) << " | "
                  << padRight(truncateUtf8(product.name.in(), 40), 40) << " | "
                  << padRight(price, 10) << " | "
                  << padRight(stock, 7) << " | "
                  << padRight(truncateUtf8(product.categoryName.in(), 26), 26)
                  << " | " << truncateUtf8(product.brandName.in(), 20) << std::endl;
    }
}

catalogue::ProductList_var listProducts(
    catalogue::CatalogueService_ptr service, std::size_t& callCount) {
    RemoteCallTimer timer("listProducts()", callCount);
    return service->listProducts();
}

catalogue::Product_var getProduct(
    catalogue::CatalogueService_ptr service, long id, std::size_t& callCount) {
    RemoteCallTimer timer("getProduct(" + std::to_string(id) + ")", callCount);
    return service->getProduct(static_cast<CORBA::Long>(id));
}

catalogue::ProductList_var searchProducts(
    catalogue::CatalogueService_ptr service,
    const std::string& query,
    std::size_t& callCount) {
    RemoteCallTimer timer("searchProducts(\"" + query + "\")", callCount);
    return service->searchProducts(query.c_str());
}

void setStock(
    catalogue::CatalogueService_ptr service,
    long id,
    bool inStock,
    std::size_t& callCount) {
    RemoteCallTimer timer(
        "setStock(" + std::to_string(id) + ", "
            + (inStock ? "true" : "false") + ")",
        callCount);
    service->setStock(static_cast<CORBA::Long>(id), inStock ? 1 : 0);
}

void printFoundOrMissing(
    catalogue::CatalogueService_ptr service,
    long id,
    std::size_t& callCount) {
    try {
        catalogue::Product_var product = getProduct(service, id, callCount);
        std::cout << "Produit " << id << " :" << std::endl;
        printProduct(product);
    } catch (const catalogue::ProductNotFound& exception) {
        std::cout << "Produit " << id << " : " << exception.message.in() << std::endl;
    }
}

int runList(catalogue::CatalogueService_ptr service, std::size_t& callCount) {
    catalogue::ProductList_var products = listProducts(service, callCount);
    std::cout << "Catalogue : " << products->length() << " produit(s)" << std::endl;
    printProductTable(products, 5);
    return 0;
}

int runGet(
    catalogue::CatalogueService_ptr service,
    const std::vector<std::string>& arguments,
    std::size_t& callCount) {
    long id = 0;
    if (arguments.size() != 1 || !parsePositiveInteger(arguments[0], id)) {
        throw std::invalid_argument("La commande get attend un ID entier positif.");
    }
    catalogue::Product_var product = getProduct(service, id, callCount);
    printProduct(product);
    return 0;
}

int runSearch(
    catalogue::CatalogueService_ptr service,
    const std::vector<std::string>& arguments,
    std::size_t& callCount) {
    if (arguments.size() != 1 || arguments[0].empty()) {
        throw std::invalid_argument("La commande search attend un texte non vide.");
    }
    catalogue::ProductList_var products =
        searchProducts(service, arguments[0], callCount);
    std::cout << "Recherche : " << products->length() << " resultat(s)" << std::endl;
    printProductTable(products, products->length());
    return 0;
}

int runSetStock(
    catalogue::CatalogueService_ptr service,
    const std::vector<std::string>& arguments,
    std::size_t& callCount) {
    long id = 0;
    if (arguments.size() != 2 || !parsePositiveInteger(arguments[0], id)) {
        throw std::invalid_argument("La commande set-stock attend un ID et true ou false.");
    }

    std::string value = arguments[1];
    std::transform(value.begin(), value.end(), value.begin(), ::tolower);
    if (value != "true" && value != "false") {
        throw std::invalid_argument("La valeur du stock doit etre true ou false.");
    }

    setStock(service, id, value == "true", callCount);
    std::cout << "Stock du produit " << id << " mis a jour en memoire." << std::endl;
    return 0;
}

int runDemo(catalogue::CatalogueService_ptr service, std::size_t& callCount) {
    catalogue::ProductList_var products = listProducts(service, callCount);
    std::cout << "\n=== Catalogue (" << products->length() << " produit(s)) ==="
              << std::endl;
    printProductTable(products, 5);

    bool receivedAccentedName = false;
    for (CORBA::ULong index = 0; index < products->length(); ++index) {
        if (std::string(products[index].name.in()).find(u8"Équerre")
                != std::string::npos) {
            receivedAccentedName = true;
            break;
        }
    }
    std::cout << "Verification du texte accentue « Équerre » : "
              << (receivedAccentedName ? "OK" : "introuvable") << std::endl;

    std::cout << "\n=== Recherche par identifiant ===" << std::endl;
    printFoundOrMissing(service, 1, callCount);
    printFoundOrMissing(service, 9999, callCount);

    catalogue::ProductList_var matches =
        searchProducts(service, u8"règle", callCount);
    std::cout << "\n=== Recherche de « règle » ("
              << matches->length() << " resultat(s)) ===" << std::endl;
    printProductTable(matches, matches->length());
    std::cout << "Verification UTF-8 de la recherche : "
              << (matches->length() == 2 ? "OK (2 resultats)" : "attention, resultat different de 2")
              << std::endl;

    std::cout << "\n=== Test du stock en memoire ===" << std::endl;
    setStock(service, 1, false, callCount);
    try {
        catalogue::Product_var product = getProduct(service, 1, callCount);
        std::cout << "Stock du produit 1 apres desactivation : "
                  << (product->inStock ? "oui" : "non") << std::endl;
    } catch (...) {
        setStock(service, 1, true, callCount);
        throw;
    }
    setStock(service, 1, true, callCount);
    std::cout << "Stock du produit 1 restaure a oui." << std::endl;

    try {
        setStock(service, 9999, true, callCount);
    } catch (const catalogue::ProductNotFound& exception) {
        std::cout << "Modification du produit 9999 : "
                  << exception.message.in() << std::endl;
    }

    return 0;
}

int runCommand(
    catalogue::CatalogueService_ptr service,
    const Options& options,
    std::size_t& callCount) {
    if (options.command == "demo") {
        if (!options.arguments.empty()) {
            throw std::invalid_argument("La commande demo n'accepte pas d'arguments.");
        }
        return runDemo(service, callCount);
    }
    if (options.command == "list") {
        if (!options.arguments.empty()) {
            throw std::invalid_argument("La commande list n'accepte pas d'arguments.");
        }
        return runList(service, callCount);
    }
    if (options.command == "get") {
        return runGet(service, options.arguments, callCount);
    }
    if (options.command == "search") {
        return runSearch(service, options.arguments, callCount);
    }
    if (options.command == "set-stock") {
        return runSetStock(service, options.arguments, callCount);
    }
    throw std::invalid_argument("Commande inconnue : " + options.command);
}

}  // namespace

int wmain(int argc, wchar_t* wideArgv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    std::size_t remoteCallCount = 0;
    int exitCode = 0;
    try {
        std::vector<std::string> arguments;
        for (int index = 1; index < argc; ++index) {
            arguments.push_back(toUtf8(wideArgv[index]));
        }
        const Options options = parseOptions(arguments);
        if (options.showHelp) {
            printUsage();
            return 0;
        }

        std::vector<std::string> orbArgumentStorage;
        orbArgumentStorage.push_back("cpp-client");
        orbArgumentStorage.push_back("-ORBnativeCharCodeSet");
        orbArgumentStorage.push_back("UTF-8");

        std::vector<char*> orbArguments;
        for (std::size_t index = 0; index < orbArgumentStorage.size(); ++index) {
            orbArguments.push_back(&orbArgumentStorage[index][0]);
        }
        orbArguments.push_back(NULL);
        int orbArgumentCount = static_cast<int>(orbArgumentStorage.size());

        CORBA::ORB_var orb = CORBA::ORB_init(orbArgumentCount, &orbArguments[0]);

        // corbaloc construit une reference IIOP vers le service de nommage.
        const std::string nameServiceUrl =
            "corbaloc::" + options.host + ":" + options.port + "/NameService";
        CORBA::Object_var nameServiceObject =
            orb->string_to_object(nameServiceUrl.c_str());

        // narrow verifie et convertit l'objet CORBA generique en contexte CosNaming.
        CosNaming::NamingContextExt_var namingContext;
        {
            RemoteCallTimer timer("NamingContextExt::_narrow", remoteCallCount);
            namingContext = CosNaming::NamingContextExt::_narrow(nameServiceObject);
        }
        if (CORBA::is_nil(namingContext)) {
            throw std::runtime_error("Le Naming Service n'a pas fourni un contexte valide.");
        }

        // Un NameComponent associe l'identifiant du service a un kind vide.
        CosNaming::Name serviceName;
        serviceName.length(1);
        serviceName[0].id = options.name.c_str();
        serviceName[0].kind = "";

        CORBA::Object_var serviceObject;
        {
            RemoteCallTimer timer("NamingContext::resolve(\"" + options.name + "\")",
                                  remoteCallCount);
            serviceObject = namingContext->resolve(serviceName);
        }

        // Le stub C++ genere depuis le meme IDL fournit le type de reference du service Java.
        catalogue::CatalogueService_var service;
        {
            RemoteCallTimer timer("CatalogueService::_narrow", remoteCallCount);
            service = catalogue::CatalogueService::_narrow(serviceObject);
        }
        if (CORBA::is_nil(service)) {
            throw std::runtime_error("La reference ne correspond pas a CatalogueService.");
        }

        CORBA::String_var ior = orb->object_to_string(service);
        std::string iorPrefix(ior.in());
        if (iorPrefix.size() > 96) {
            iorPrefix = iorPrefix.substr(0, 96) + "...";
        }
        std::cout << "Client : C++ / omniORB " << omniORB::versionString() << "\n"
                  << "Service : serveur Java\n"
                  << "Repository ID : " << catalogue::CatalogueService::_PD_repoId << "\n"
                  << "Debut de l'IOR : " << iorPrefix << std::endl;

        exitCode = runCommand(service, options, remoteCallCount);
        orb->destroy();
    } catch (const catalogue::ProductNotFound& exception) {
        std::cerr << "Erreur : " << exception.message.in() << std::endl;
        exitCode = 6;
    } catch (const CosNaming::NamingContext::NotFound&) {
        std::cerr << "Erreur : service introuvable dans le Naming Service." << std::endl;
        exitCode = 5;
    } catch (const CORBA::COMM_FAILURE&) {
        std::cerr << "Erreur : impossible de communiquer avec le serveur CORBA. "
                  << "Verifiez que orbd et le serveur Java sont demarres." << std::endl;
        exitCode = 4;
    } catch (const CORBA::TRANSIENT&) {
        std::cerr << "Erreur : le serveur CORBA est temporairement indisponible. "
                  << "Verifiez orbd et le serveur Java." << std::endl;
        exitCode = 4;
    } catch (const CORBA::Exception& exception) {
        std::cerr << "Erreur CORBA : " << exception._name() << std::endl;
        exitCode = 7;
    } catch (const std::exception& exception) {
        std::cerr << "Erreur : " << exception.what() << std::endl;
        printUsage();
        exitCode = 2;
    }

    std::cout << "Nombre d'appels CORBA distants : "
              << remoteCallCount << std::endl;
    return exitCode;
}
