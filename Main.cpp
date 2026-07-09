#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "graph/CityGraph.cpp"
#include "graph/Location.cpp"
#include "service/RouteService.cpp"
#include "vehicle/Vehicle.cpp"
#include "vehicle/Bike.cpp"
#include "vehicle/Auto.cpp"
#include "vehicle/Sedan.cpp"
#include "vehicle/SUV.cpp"
#include "factory/VehicleFactory.cpp"
#include "pricing/PricingStrategy.cpp"
#include "pricing/NormalPricing.cpp"
#include "pricing/SurgePricing.cpp"
#include "pricing/PoolPricing.cpp"
#include "service/PricingService.cpp"
#include "domain/Driver.cpp"
#include "domain/Rider.cpp"
#include "domain/Ride.cpp"
#include "matching/DriverMatch.cpp"
#include "service/DriverMatchingService.cpp"
#include "service/NotificationService.cpp"
#include "service/RideService.cpp"

using namespace std;

string toUpperCase(string value) {
    transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return (char)toupper(c);
    });
    return value;
}

string jsonEscape(const string& value) {
    string escaped;
    for (char c : value) {
        if (c == '"') escaped += "\\\"";
        else if (c == '\\') escaped += "\\\\";
        else if (c == '\n') escaped += "\\n";
        else escaped += c;
    }
    return escaped;
}

string driverStatusName(DriverStatus status) {
    if (status == AVAILABLE) return "AVAILABLE";
    if (status == ON_TRIP) return "ON_TRIP";
    return "OFFLINE";
}

class DemoContext {
public:
    CityGraph* city;
    RouteService* routeService;
    VehicleFactory* vehicleFactory;
    PricingStrategy* normalPricing;
    PricingStrategy* surgePricing;
    PricingStrategy* poolPricing;
    PricingService* pricingService;
    NotificationService* notificationService;
    DriverMatchingService* matchingService;
    RideService* rideService;
    vector<Location*> locations;
    vector<Driver*> drivers;

    DemoContext() {
        city = new CityGraph();

        Location* cp = new Location("CP", "Connaught Place", 28.6315, 77.2167);
        Location* kb = new Location("KB", "Karol Bagh", 28.6519, 77.1907);
        Location* hk = new Location("HK", "Hauz Khas", 28.5494, 77.2001);
        Location* saket = new Location("SAKET", "Saket", 28.5245, 77.2066);
        Location* dwarka = new Location("DWARKA", "Dwarka", 28.5921, 77.0460);
        Location* noida = new Location("NOIDA", "Noida Sector 18", 28.5708, 77.3261);

        locations = {cp, kb, hk, saket, dwarka, noida};
        for (Location* location : locations) {
            city->addLocation(location);
        }

        city->addRoad(cp, kb, 24.0);
        city->addRoad(cp, hk, 30.0);
        city->addRoad(kb, hk, 28.0);
        city->addRoad(hk, saket, 22.0);
        city->addRoad(cp, noida, 32.0);
        city->addRoad(hk, noida, 35.0);
        city->addRoad(kb, dwarka, 34.0);
        city->addRoad(hk, dwarka, 36.0);
        city->addRoad(saket, noida, 38.0);

        routeService = new RouteService(city);
        vehicleFactory = new VehicleFactory();
        normalPricing = new NormalPricing();
        surgePricing = new SurgePricing(1.5);
        poolPricing = new PoolPricing(0.75);
        pricingService = new PricingService(normalPricing);
        notificationService = new NotificationService();
        matchingService = new DriverMatchingService(routeService);
        rideService = new RideService(
            routeService,
            matchingService,
            notificationService,
            pricingService,
            vehicleFactory
        );

        drivers.push_back(new Driver("D1", "Ramesh", kb, vehicleFactory->createVehicle("SEDAN")));
        drivers.push_back(new Driver("D2", "Suresh", hk, vehicleFactory->createVehicle("SEDAN")));
        drivers.push_back(new Driver("D3", "Ganesh", noida, vehicleFactory->createVehicle("SEDAN")));
        drivers.push_back(new Driver("D4", "Mahesh", dwarka, vehicleFactory->createVehicle("SUV")));
        drivers.push_back(new Driver("D5", "Vikram", kb, vehicleFactory->createVehicle("BIKE")));

        Driver* dinesh = new Driver("D6", "Dinesh", hk, vehicleFactory->createVehicle("SEDAN"));
        dinesh->setStatus(ON_TRIP);
        drivers.push_back(dinesh);
    }

    Location* locationById(string id) {
        return city->getLocation(toUpperCase(id));
    }
};

void printLocationsJson(DemoContext& app) {
    cout << "{\"locations\":[";
    for (int i = 0; i < (int)app.locations.size(); i++) {
        Location* location = app.locations[i];
        if (i) cout << ",";
        cout << "{\"id\":\"" << jsonEscape(location->getId())
             << "\",\"name\":\"" << jsonEscape(location->getName())
             << "\",\"lat\":" << fixed << setprecision(4) << location->getLatitude()
             << ",\"lng\":" << fixed << setprecision(4) << location->getLongitude()
             << "}";
    }
    cout << "]}";
}

void printDriversJson(DemoContext& app) {
    cout << "{\"drivers\":[";
    for (int i = 0; i < (int)app.drivers.size(); i++) {
        Driver* driver = app.drivers[i];
        if (i) cout << ",";
        cout << "{\"id\":\"" << jsonEscape(driver->getId())
             << "\",\"name\":\"" << jsonEscape(driver->getName())
             << "\",\"status\":\"" << driverStatusName(driver->getStatus())
             << "\",\"vehicle\":\"" << driver->getVehicle()->getTypeName()
             << "\",\"location\":\"" << jsonEscape(driver->getCurrentLocation()->getName())
             << "\",\"locationId\":\"" << jsonEscape(driver->getCurrentLocation()->getId())
             << "\"}";
    }
    cout << "]}";
}

void printRoutePathJson(RouteResult* route) {
    cout << "[";
    vector<Location*> path = route->getPath();
    for (int i = 0; i < (int)path.size(); i++) {
        if (i) cout << ",";
        cout << "{\"id\":\"" << jsonEscape(path[i]->getId())
             << "\",\"name\":\"" << jsonEscape(path[i]->getName())
             << "\",\"lat\":" << fixed << setprecision(4) << path[i]->getLatitude()
             << ",\"lng\":" << fixed << setprecision(4) << path[i]->getLongitude()
             << "}";
    }
    cout << "]";
}

void printLocationPathJson(vector<Location*> path) {
    cout << "[";
    for (int i = 0; i < (int)path.size(); i++) {
        if (i) cout << ",";
        cout << "{\"id\":\"" << jsonEscape(path[i]->getId())
             << "\",\"name\":\"" << jsonEscape(path[i]->getName())
             << "\",\"lat\":" << fixed << setprecision(4) << path[i]->getLatitude()
             << ",\"lng\":" << fixed << setprecision(4) << path[i]->getLongitude()
             << "}";
    }
    cout << "]";
}

void printMatchesJson(vector<DriverMatch*> matches) {
    cout << "[";
    for (int i = 0; i < (int)matches.size(); i++) {
        Driver* driver = matches[i]->getDriver();
        if (i) cout << ",";
        cout << "{\"driverId\":\"" << jsonEscape(driver->getId())
             << "\",\"name\":\"" << jsonEscape(driver->getName())
             << "\",\"etaMinutes\":" << matches[i]->getEtaMinutes()
             << ",\"vehicle\":\"" << driver->getVehicle()->getTypeName()
             << "\",\"status\":\"" << driverStatusName(driver->getStatus())
             << "\",\"location\":\"" << jsonEscape(driver->getCurrentLocation()->getName())
             << "\"}";
    }
    cout << "]";
}

int runApi(int argc, char* argv[]) {
    DemoContext app;

    string command = argc > 2 ? argv[2] : "simulate";
    if (command == "locations") {
        printLocationsJson(app);
        return 0;
    }
    if (command == "drivers") {
        printDriversJson(app);
        return 0;
    }

    string sourceId = argc > 3 ? argv[3] : "CP";
    string destinationId = argc > 4 ? argv[4] : "SAKET";
    string vehicleType = argc > 5 ? toUpperCase(argv[5]) : "SEDAN";
    string stopId = argc > 6 ? argv[6] : "";
    string action = argc > 7 ? argv[7] : "quote";

    Location* source = app.locationById(sourceId);
    Location* destination = app.locationById(destinationId);
    Location* stop = stopId.empty() || stopId == "NONE" ? nullptr : app.locationById(stopId);

    if (!source || !destination) {
        cout << "{\"error\":\"Unknown source or destination\"}";
        return 1;
    }

    Rider* rider = new Rider("WEB-RIDER", "Asha");
    Ride* ride = app.rideService->createRide(rider, vehicleType, source, destination);
    vector<DriverMatch*> matches = app.matchingService->findNearestDrivers(
        ride->getSource(),
        app.drivers,
        ride->getVehicle()->getTypeName(),
        3
    );

    double cancellationFee = 0.0;
    if (!matches.empty() && action != "quote") {
        app.rideService->assignDriver(ride, matches[0]->getDriver());
    }
    if (!matches.empty() && (action == "start" || action == "addStop" || action == "complete")) {
        app.rideService->startRide(ride);
    }
    if (stop && (action == "addStop" || action == "complete")) {
        ostringstream muted;
        streambuf* oldBuffer = cout.rdbuf(muted.rdbuf());
        app.rideService->addStop(ride, stop);
        cout.rdbuf(oldBuffer);
    }
    if (action == "complete") {
        app.rideService->completeRide(ride);
    }
    if (action == "cancel") {
        cancellationFee = app.rideService->cancelRide(ride);
    }

    vector<Location*> routeWaypoints;
    routeWaypoints.push_back(source);
    for (Location* rideStop : ride->getStops()) {
        routeWaypoints.push_back(rideStop);
    }
    routeWaypoints.push_back(destination);

    vector<Location*> combinedPath;
    bool routeFound = true;
    for (int i = 0; i + 1 < (int)routeWaypoints.size(); i++) {
        RouteResult* leg = app.routeService->findShortestRoute(routeWaypoints[i], routeWaypoints[i + 1]);
        if (!leg->isFound()) {
            routeFound = false;
            continue;
        }

        vector<Location*> legPath = leg->getPath();
        for (int j = 0; j < (int)legPath.size(); j++) {
            if (!combinedPath.empty() && j == 0) continue;
            combinedPath.push_back(legPath[j]);
        }
    }

    cout << fixed << setprecision(2);
    cout << "{\"ride\":{"
         << "\"id\":\"" << ride->getId() << "\","
         << "\"rider\":\"" << jsonEscape(ride->getRider()->getName()) << "\","
         << "\"vehicle\":\"" << ride->getVehicle()->getTypeName() << "\","
         << "\"source\":\"" << jsonEscape(source->getName()) << "\","
         << "\"destination\":\"" << jsonEscape(destination->getName()) << "\","
         << "\"status\":\"" << rideStatusName(ride->getStatus()) << "\","
         << "\"distanceKm\":" << ride->getDistanceKm() << ","
         << "\"timeMinutes\":" << ride->getTimeMinutes() << ","
         << "\"fare\":" << ride->getFare() << ","
         << "\"cancellationFee\":" << cancellationFee << ",";
    cout << "\"driver\":";
    if (ride->getDriver()) {
        Driver* driver = ride->getDriver();
        cout << "{\"id\":\"" << jsonEscape(driver->getId())
             << "\",\"name\":\"" << jsonEscape(driver->getName())
             << "\",\"vehicle\":\"" << driver->getVehicle()->getTypeName()
             << "\",\"status\":\"" << driverStatusName(driver->getStatus())
             << "\"}";
    } else {
        cout << "null";
    }
    cout << ",\"stops\":[";
    vector<Location*> stops = ride->getStops();
    for (int i = 0; i < (int)stops.size(); i++) {
        if (i) cout << ",";
        cout << "{\"id\":\"" << jsonEscape(stops[i]->getId())
             << "\",\"name\":\"" << jsonEscape(stops[i]->getName()) << "\"}";
    }
    cout << "]},\"matches\":";
    printMatchesJson(matches);
    cout << ",\"route\":{\"found\":" << (routeFound ? "true" : "false")
         << ",\"distanceKm\":" << ride->getDistanceKm()
         << ",\"timeMinutes\":" << ride->getTimeMinutes()
         << ",\"path\":";
    printLocationPathJson(combinedPath);
    cout << "}}";

    return 0;
}

int runConsoleDemo() {
    DemoContext app;

    Rider* asha = new Rider("R1", "Asha");

    cout << "=== 1. Book a ride ===" << endl;

    Ride* ride = app.rideService->createRide(
        asha,
        "SEDAN",
        app.locationById("CP"),
        app.locationById("SAKET")
    );

    cout << "Requested: " << ride->getSource()->getName() << " -> "
         << ride->getDestination()->getName()
         << " in a " << ride->getVehicle()->getTypeName() << endl;
    cout << fixed << setprecision(2);
    cout << "Trip: " << ride->getDistanceKm() << " km, " << ride->getTimeMinutes() << " min" << endl;

    cout << "=== 2. Find & notify top 2 nearest Sedan drivers ===" << endl;
    vector<DriverMatch*> matches = app.rideService->notifyNearbyDrivers(ride, app.drivers, 2);
    cout << endl;

    cout << "=== 3. Assign & start ===" << endl;
    Driver* acceptedDriver = matches[0]->getDriver();

    app.rideService->assignDriver(ride, acceptedDriver);
    cout << acceptedDriver->getName() << " accepted. Status: " << rideStatusName(ride->getStatus()) << endl;

    app.rideService->startRide(ride);
    cout << "Status: " << rideStatusName(ride->getStatus()) << endl;
    cout << endl;

    cout << "Fare before adding stop: Rs " << ride->getFare() << endl;

    cout << "=== 4. Add a stop mid-ride ===" << endl;
    app.rideService->addStop(ride, app.locationById("KB"));
    cout << endl;

    cout << "Fare after adding stop : Rs " << ride->getFare() << endl;

    cout << "=== 5. Complete the ride ===" << endl;
    app.rideService->completeRide(ride);

    app.rideService->printReceipt(ride);

    cout << endl;

    cout << "=== 6. A second ride that gets cancelled ===" << endl;
    Rider* bhuvan = new Rider("R2", "Bhuvan");

    Ride* ride2 = app.rideService->createRide(bhuvan, "SEDAN", app.locationById("CP"), app.locationById("NOIDA"));
    vector<DriverMatch*> matches2 = app.rideService->notifyNearbyDrivers(ride2, app.drivers, 2);

    if (!matches2.empty()) {
        app.rideService->assignDriver(ride2, matches2[0]->getDriver());
        cout << matches2[0]->getDriver()->getName() << " assigned." << endl;
    }

    double fee = app.rideService->cancelRide(ride2);
    cout << fixed << setprecision(2);
    cout << "Rider cancelled after assignment. Status: " << rideStatusName(ride2->getStatus())
         << ". Cancellation fee: Rs " << fee << endl;

    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--api") {
        return runApi(argc, argv);
    }

    return runConsoleDemo();
}
