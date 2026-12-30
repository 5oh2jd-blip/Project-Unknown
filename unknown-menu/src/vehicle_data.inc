// Vehicle classes and models for the Spawn page, from data/vehicles.txt (GTA VI 1.0.2.1).
#pragma once
struct VehClass {
    const char* name;
    const char* const* names;
    const char* const* models;
    int count;
};

static const char* const kCarNames0[] = {"Emerus", "Furia", "Tempesta", "Thrax", "Vitello", "Zorrusso"};
static const char* const kCarModels0[] = {"emerus", "furia", "tempesta", "thrax", "vitello", "zorrusso"};
static const char* const kCarNames1[] = {"Banshee", "Carbonizzare", "Comet S2", "Comet (1988)", "Coquette", "Coquette D10", "Elegy (1990)", "Growler", "Itali RSX", "Jugular", "Neon"};
static const char* const kCarModels1[] = {"banshee", "carbonizzare", "comet7", "cometretro", "coquette", "coquette4", "elegy", "growler", "italirsx", "jugular", "neon"};
static const char* const kCarNames2[] = {"Cheetah (1995)", "Coquette (1964)", "Devanity (1959)", "Impaler (1980)", "Infernus (1996)", "Lasso (1990)", "Mamba GT (1964)", "Manana (1977)", "Parkland (1971)", "Sentinel (1985)", "Stanier (1955)", "Sungrazer (1961)", "Woodland (1985)", "Kit Car"};
static const char* const kCarModels2[] = {"cheetah2", "coquette2", "devanity", "impaler6", "infernus2", "lasso", "mambagt", "manana", "parkland", "sentinelclassic2", "stanier55", "sungrazer", "woodland", "wymankitcar"};
static const char* const kCarNames3[] = {"Buccaneer (1965)", "Chino (1965)", "Deviant (1972)", "Dominator", "Dominator GT", "Dominator (1965)", "Gauntlet Hellfire", "Gauntlet Custom (1969)", "Phoenix (1977)", "Ruiner (1982)", "Stallion (1968)", "Transgressor (1967)", "Tulip (1972)", "Tulip M-100 (1978)", "Vamos (1974)"};
static const char* const kCarModels3[] = {"buccaneer", "chino", "deviant", "dominator", "dominator9", "dominatorclassic", "gauntlet4", "gauntlet5", "phoenix", "ruiner", "stallion", "transgressor", "tulip", "tulip2", "vamos"};
static const char* const kCarNames4[] = {"Akane", "Animus", "Arcturus (1993)", "Asterope GZ", "Blista (1985)", "Bogan", "Buffalo (2007)", "Buffalo (2019)", "Chavos XS", "Cypher", "Dominator ASP", "8F Drafter", "Emperor (1985)", "Feroci (1998)", "FR36", "Futo (1985)", "Greta", "Grouse (1992)", "Hermes (1950)", "Hustler (1932)", "Impaler SZ (1995)", "Intruder", "Jubilee", "Lowline", "Impaler (2020)", "Paragon", "Penumbra", "Penumbra FF (1997)", "PMP 700", "Primo", "Raiden", "Schafter V12", "Schafter S", "Schutzen", "Slamvan (1956)", "Stanier (1998)", "Stanier G2", "Sugoi", "Sultan", "Tailgater S", "Vectre", "Vigero ZX Convertible", "V-STR", "Willard", "Windsor Drop", "APOC"};
static const char* const kCarModels4[] = {"akane", "animus", "arcturus", "asterope2", "blista2", "bogan", "buffalo", "buffalo6", "chavosxs", "cypher", "dominator7", "drafter", "emperor", "feroci", "fr36", "futo", "greta", "grouse", "hermes", "hustler", "impaler5", "intruder", "jubilee", "lowline", "meritlx", "paragon", "penumbra", "penumbraff", "pmp700", "primo", "raiden", "schafter3", "schafters", "schutzen", "slamvan", "stanier", "stanierg2", "sugoi", "sultan", "tailgater2", "vectre", "vigero3", "vstr", "willard", "windsor2", "zion2"};
static const char* const kCarNames5[] = {"Aleutian", "Allander", "Astron", "Baller", "Baller ST-D", "Bison", "Bison 1800", "Bison 3800", "Bison 900 (1995)", "Bobcat XL (1984)", "Caracara 4x4", "Cavalcade XL", "Contender", "Crawler (1982)", "Bobcat 500 (1955)", "Dorado", "Dubsta", "Ganado (1970)", "Granger", "Granger 3600LX", "Gresley XT", "Hellion (1995)", "Kamacho", "Landstalker XL", "Montagne", "Montagne Pickup", "Montagne XL", "Picador (1972)", "Rancher (1986)", "Rebel (1984)", "Rebla GTS", "Reclaimer", "Reclaimer (1970)", "Riata", "Riata (1970)", "Sandking XL", "Sandking XT", "Toros", "Walton (1981)", "XLS", "Yosemite (1967)", "Yosemite 1500"};
static const char* const kCarModels5[] = {"aleutian", "allander", "astron", "baller2", "baller8", "bison", "bison1800", "bison3800", "bison900", "bobcatxl", "caracara4x4", "cavalcade3", "contender", "crawler", "declasse500", "dorado", "dubsta", "ganado", "granger", "granger3600lx", "gresleyxt", "hellion", "kamacho", "landstalker2", "montagne", "montagnepu", "montagnexl", "picador", "rancher", "rebel", "reblagts", "reclaimer", "reclaimerclassic", "riata", "riataclassic", "sandking_4dr", "sandkingxt", "toros", "walton", "xls", "yosemite", "yosemite1500"};
static const char* const kCarNames6[] = {"Bandito (1977)", "Injection (1973)", "Bison (1995)", "Blast", "Street Blazer", "Dominator Buggy (1967)", "Marshall", "Mesa", "Outlaw", "Swamp Blaster", "Verus", "Wastelander"};
static const char* const kCarModels6[] = {"bandito", "bfinjection4", "bison4", "blast", "blazer4", "dominatorbuggy", "marshall", "mesa", "outlaw", "swamp", "verus", "wastelander"};
static const char* const kCarNames7[] = {"Airport Bus", "Boxville", "Burrito (1998)", "Bus", "Bus (Damaged)", "Bus (Wrecked)", "Dashound", "Journey (1978)", "Sojourn", "Moocher (1983)", "Rental Bus", "Rumpo", "Shifter", "Shuttle", "Speedo", "Spritz", "Taco Van", "Trotter (1995)", "Vivanite", "Voyager", "Youga (1974)", "Youga XL (1979)"};
static const char* const kCarModels7[] = {"airbus", "boxville", "burrito", "bus2", "bus2_dmg", "bus2_frag", "coach", "journey", "minivan", "moocher", "rentalbus", "rumpo", "shifter", "shuttle", "speedo", "spritz", "taco", "trotter", "vivanite", "voyager", "youga2", "yougaxl"};
static const char* const kCarNames8[] = {"Alvino V1", "Aphid", "Avarus", "BMX", "Carbon RS", "Cliffhanger (1972)", "Cruiser", "Crusher", "Double-T", "FAN-E", "Enduro (1972)", "Erode", "Esskey", "FCR 1000", "Lectro", "Lombike", "Manchez", "Boomazoom", "Nightblade", "Nimbe", "Pulsebike", "Ragno", "Sanchez", "Scorcher", "SFB 1000", "Sovereign 107", "Aerobike", "Wheelchair", "Zombie Bobber"};
static const char* const kCarModels8[] = {"alvinov1", "aphid", "avarus", "bmx", "carbonrs", "cliffhanger", "cruiser", "crusher", "double", "eboost", "enduro", "erode", "esskey", "fcr", "lectro", "lombike", "manchez", "mobilityscooter", "nightblade2", "nimbe", "pulsebike", "ragno", "sanchez", "scorcher", "sfb1000", "sovereign107", "tribike", "wheelchair", "zombieb"};
static const char* const kCarNames9[] = {"Airtug", "Bale Trailer", "Benson (1997)", "Biff", "Bulldozer", "Caddy", "Caddy (1982)", "CR5013", "B3000 Excavator", "Dump", "Lifta", "Furrow TC 2350", "Golfer (1932)", "Grain Trailer", "Guardian TX2", "Hauler", "Iota", "MB2-10", "Mucker", "Mule", "Packer", "Phantom Custom (1981)", "Ripley", "Rubble", "Sprayer", "Spreader", "TH42 Telehandler", "D7700", "Yankee (1980)", "Fieldmaster (1999)"};
static const char* const kCarModels9[] = {"airtug", "baletrailer", "benson", "biff", "bulldozer", "caddy", "caddy2", "crane", "digger", "dump", "forklift", "furrowtc2350", "golfcarthotrod", "graintrailer", "guardiantx2", "hauler", "iota", "mb210", "muckspreader", "mule", "packer", "phantom3", "ripley", "rubble", "sprayer", "spreader", "telehandler", "tiptruck", "towtruck", "tractor2"};
static const char* const kCarNames10[] = {"Ambulance (Version 2)", "Police Garda", "Police Como", "Police Rhode", "Lifeguard Verus", "Police Verus"};
static const char* const kCarModels10[] = {"ambulance2", "coastguard", "dinghy", "rhode", "verus", "verus"};
static const char* const kCarNames11[] = {"Ambulance", "Ambulance", "APC", "Brigade", "Cargobob", "Garda", "Crake", "Pumper", "P-996 LAZER", "Patriot (1992)", "Police Maverick", "Rhino Tank", "Ridgway", "Police Riot", "Stockade (1999)", "Valkyrie"};
static const char* const kCarModels11[] = {"ambulance", "ambulance2", "apc", "brigade", "cargobob", "coastguard", "crake", "firetruk2", "lazer", "patriot3", "polmav", "rhino", "ridgway", "riot", "stockade", "valkyrie"};
static const char* const kCarNames12[] = {"Bus (Version 2)", "Packer (Version 2)", "Scorcher (Version 2)"};
static const char* const kCarModels12[] = {"bus2", "packer", "scorcher"};
static const char* const kCarNames13[] = {"Buzzard", "Maverick", "Sea Sparrow", "SuperVolito", "Swift", "Volatus"};
static const char* const kCarModels13[] = {"buzzard", "maverick", "seasparrow", "supervolito", "swift", "volatus"};
static const char* const kCarNames14[] = {"Streamer 216-C", "Dodo", "Duster", "300-H", "DZY 200", "DZY 80", "020", "015A", "Mallard", "Mammatus", "Nimbus", "Shamal"};
static const char* const kCarModels14[] = {"216cstreamer", "dodo", "duster", "duster2", "dzy200", "dzy80", "jet", "jet2", "mallard", "mammatus", "nimbus", "shamal"};
static const char* const kCarNames15[] = {"Airgator", "Azure", "500", "Bombora", "Calder", "Clarion", "Cretacean", "Dibnah", "Como", "Flatdeck", "Fortune", "Hemming (1985)", "Inflatable Flamingo", "Inflatable Towring", "Kayak", "L35P", "Marquis", "Nepa", "Pontoon", "Rhode", "Seacab", "Sea Enchantress", "Seashark", "Sedna", "Shasa", "L20S", "700 GT", "Squalo", "Tao", "Torlan", "Yakuruna"};
static const char* const kCarModels15[] = {"airgator", "azure", "blade500", "bombora", "calder", "clarion", "cretacean", "dibnah", "dinghy", "flatdeck", "fortune", "hemming", "inflatableflamingo", "inflatabletowring", "kayak", "lurepredator", "marquis", "nepa", "pontoon", "rhode", "seacab", "seaenchantress", "seashark", "sedna", "shasa", "skivvy", "speeder700gt", "squalo", "tao", "torlan", "yakuruna"};

static const char* const kCarNames16[] = {"Airmule", "Freight Train", "Freight Car", "Freight Container", "Freight Trailer", "Metromule", "Metrotrain", "Quad Trailer", "TR5000", "Advert Trailer", "Baggage Trailer", "Baggage Trailer", "Boat Trailer", "Boat Trailer", "Trailer", "Boat Trailer", "Boat Trailer", "Trailer", "Trailer", "Trailer", "Trailer", "Trailer", "Gooseneck Trailer", "Trailer", "Trailer", "Trailer", "Trailers", "Trailer", "Trailer", "Trailer", "Trailer", "Trailer", "Wyman Trailer", "AML 205", "AML C2"};
static const char* const kCarModels16[] = {"airmule", "freight", "freightcar", "freightgrain", "freighttrailer", "metromule", "metrotrain2", "quadtrailer", "tankercar", "traileradvert", "trailerbaggage1", "trailerbaggage2", "trailerboats1", "trailerboats2", "trailerboats3", "trailerboats4", "trailerboats5", "trailerbox", "trailercar", "trailerfood", "trailerfuel", "trailergenerator", "trailergooseneck", "trailerjetfuel", "trailerlivestock", "trailermotorbike", "trailers", "trailersmall", "trailersmoker", "trailertip", "traileruld1", "traileruld2", "trailerwyman", "train", "traincar2"};

static const VehClass kVehicleClasses[] = {
    {"Super", kCarNames0, kCarModels0, 6},
    {"Sports", kCarNames1, kCarModels1, 11},
    {"Sports Classics", kCarNames2, kCarModels2, 14},
    {"Muscle", kCarNames3, kCarModels3, 15},
    {"Coupes & Sedans", kCarNames4, kCarModels4, 46},
    {"SUVs & Pickups", kCarNames5, kCarModels5, 42},
    {"Off-Road", kCarNames6, kCarModels6, 12},
    {"Vans & Buses", kCarNames7, kCarModels7, 22},
    {"Motorcycles & Bicycles", kCarNames8, kCarModels8, 29},
    {"Industrial & Utility", kCarNames9, kCarModels9, 30},
    {"Police & Service", kCarNames10, kCarModels10, 6},
    {"Emergency & Military", kCarNames11, kCarModels11, 16},
    {"Special Versions", kCarNames12, kCarModels12, 3},
    {"Helicopters", kCarNames13, kCarModels13, 6},
    {"Planes", kCarNames14, kCarModels14, 12},
    {"Boats", kCarNames15, kCarModels15, 31},
    {"Trailers & Trains", kCarNames16, kCarModels16, 35},
};
static constexpr int kVehicleClassCount = static_cast<int>(sizeof(kVehicleClasses) / sizeof(kVehicleClasses[0]));
static const char* const kVehicleClassNames[] = {"Super", "Sports", "Sports Classics", "Muscle", "Coupes & Sedans", "SUVs & Pickups", "Off-Road", "Vans & Buses", "Motorcycles & Bicycles", "Industrial & Utility", "Police & Service", "Emergency & Military", "Special Versions", "Helicopters", "Planes", "Boats", "Trailers & Trains"};
