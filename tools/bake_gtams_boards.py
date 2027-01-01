#!/usr/bin/env python3
"""Shop variety from the real city (data/gtams/retail_osm.json, tools/fetch_retail_osm.py).

1. NAMED boards: the supermarkets, every chain with three or more branches in the built map and the
   flagship places visitors know. Each stands at its own address: rows with "src": "osm" in
   data/gtams/retail_placements.json (rewritten on every run; hand-made rows win).
2. TRADE boards: descriptive Dutch boards by trade. An anonymous front takes the trade of the real
   business nearest to it (GTAMS_TRADES), so a street of tailors looks like one.
Output: src/gtams/boards_data.inc, then run tools/gtams_place.py for retail.inc.
"""
import glob, json, os, re, unicodedata
from collections import Counter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
D = lambda *p: os.path.join(ROOT, *p)
X0, X1, Z0, Z1 = (int(v) for v in re.search(r"MAP_X0 = (-?\d+), MAP_X1 = (-?\d+), MAP_Z0 = (-?\d+), MAP_Z1 = (-?\d+);", open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../src/gtams.cpp")).read()).groups())
# Only where the city is built: a baked building stands within 40 m.
BUILT = {(int(float(m[0]) // 40) + i, int(float(m[1]) // 40) + j) for f in glob.glob(D("src/gtams/*_data.inc"))
         for m in re.findall(r"MASS_\d+_TRI_N, [\d.]+f, (-?[\d.]+)f, (-?[\d.]+)f", open(f).read()) for i in (-1, 0, 1) for j in (-1, 0, 1)}
OSM = [q for q in json.load(open(D("data/gtams/retail_osm.json"))) if X0 + 5 < q[6] < X1 - 5 and Z0 + 5 < q[7] < Z1 - 5 and (q[6] // 40, q[7] // 40) in BUILT]
NIEUWMARKT = (-130, 110, -110, 150)  # the reference square: nothing changes there without the user's OK


def key(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]", "", s)


def ascii_(s):
    return unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode()


# name on the board | trade | line under it | board, letters, trim | other names in OSM
NAMED = """
Dirk|g|SUPERMARKT|d0121a ffffff ffffff|
Lidl|g|SUPERMARKT|0050aa fff000 e3000b|
Vomar|g|VOORDEELMARKT|e2001a ffffff ffdd00|
Ekoplaza|g|BIOLOGISCHE SUPERMARKT|3b7a2a ffffff f5c518|Ekoplaza Foodmarqt
Sterk|g|AVONDWINKEL|1a1a1a f5c518 f5c518|
Bilder & De Clercq|g|KOKEN * VERS|f4ead0 1a3a2a 7ab040|
Action|c|KLEINE PRIJZEN|0a5aa8 ffffff ffffff|
Zeeman|c|TEXTIELSUPERS|ffd400 0a3a8a 0a3a8a|
Dille & Kamille|q|KEUKEN * TUIN|f4f0e4 24301c 24301c|
Xenos|s|WONEN * KOKEN|e36b12 ffffff ffffff|
Blokker|s|HUISHOUD|e36b12 ffffff ffffff|
Flying Tiger|s|COPENHAGEN|f4f0e4 111111 111111|Flying Tiger Copenhagen
Tours & Tickets|s|BOOTSTOUR * GRACHTEN|1f3f9a ffffff f5c518|Tours & Tickets J. van Beek B.V.
New York Pizza|p|PIZZA|141414 ffffff d0121a|
Domino's|p|PIZZA|0b648f ffffff e31837|
STACH|d|FOOD * KOFFIE|f4f0e4 141414 141414|
Henri Willig|d|CHEESE & MORE|f5c518 1a3a8a d0121a|Cheese & More;Cheese & More by Henri Willig;Henri Willig Cheese;Henri Willig Cheese & More;Henri Willig Cheese Shop
Amsterdam Cheese Company|d|KAAS PROEVERIJ|141414 f5c518 f5c518|
De Kaaskamer|d|KAAS SINDS 1994|f7e7a0 6a2a1a c8a050|De Kaaskamer van Amsterdam
Cheese Museum|d|AMSTERDAM|f5c518 141414 d0121a|Amsterdam Cheese Museum
SportCity|x|FITNESS|141414 7ab040 7ab040|
Basic-Fit|x|FITNESS|f47b20 ffffff ffffff|
Bagels & Beans|y|BAGELS * COFFEE|f4ead0 8a1a1a 7ab040|
Coffee Company|y|ESPRESSO|141414 ffffff d0121a|
Starbucks|y|COFFEE|00704a ffffff ffffff|
Dunkin'|y|DONUTS * COFFEE|ffffff e3127e f58220|
IJscuypje|y|SCHEPIJS|f4f0e4 e5186f 58b0d0|
Dolce & Gelato|y|GELATO|f7b8d0 6a2a3a ffffff|
Episode|c|VINTAGE CLOTHING|141414 f5c518 f5c518|
Wok to Walk|r|FRESH WOK|e36b12 ffffff 141414|
Wok To Go|r|NOODLES * RICE|8a1a1a f5d000 f5d000|
Pizza Beppe|p|NAPOLETANA|1f5fae ffffff ffffff|
Samsonite|c|REISGOED|0c2a5a ffffff ffffff|
Het Zwarte Fietsenplan|m|FIETSEN|111111 ffffff d0121a|
Sissy-Boy|c|HOMELAND|f4f0ec 141414 c8a050|
We Are Labels|c|FASHION|ffffff 141414 141414|
Simon Levelt|y|KOFFIE * THEE|7a1420 f4ead0 c8a050|Simon Lévelt
Q&Q|c|SCARVES * GIFTS|141414 f4f0ec c8a050|
Fabel Friet|r|FRITES * PARMEZAAN|f5c518 141414 ffffff|
Stromma|s|CANAL CRUISES|0a4a8a ffffff f5c518|Stromma Canal Cruises;Stromma | Canal Tours Amsterdam;Canal Tours Amsterdam
Takumi Ramen|r|RAMEN|141414 ffffff d0121a|
The Seafood Bar|r|FISH * OYSTERS|ffffff 14306a 14306a|
Bake my Day|y|BAKERY|d0121a ffffff ffffff|
La Panetteria|y|BROOD * PANINI|f4ead0 6a2a1a c8a050|
Vlaamsch Broodhuys|y|DESEMBROOD|f4ead0 24180c c8a050|Vlaamsch Broodhuis
Fiets & Service|m|REPARATIE|1f5fae ffffff f5c518|
Joe & The Juice|y|JUICE * COFFEE|f7c8d8 141414 141414|
SLA|r|SALADS|7ab040 ffffff ffffff|
Toastable|y|TOSTI|f5a21c 141414 141414|
Fjall Raven|c|OUTDOOR|7a1420 ffffff ffffff|Fjäll Raven
Hunkemoller|c|LINGERIE|141414 f7b8d0 f7b8d0|Hunkemöller
La Perla|p|PIZZERIA|f4f0e4 1a7a3c d0121a|
Levi's|c|DENIM|c41230 ffffff ffffff|
The Sting|c|FASHION|141414 ffffff ffffff|
Timberland|h|BOOTS|f28a30 141414 141414|
UNIQLO|c|LIFEWEAR|e60012 ffffff ffffff|Uniqlo
Captain Candy|d|SNOEP|58b0d0 ffffff e5186f|
Printerette|o|COPY * PRINT|1f5fae ffffff f5c518|
Kiehl's|x|SINCE 1851|f4f0e4 141414 141414|
LUSH|x|HANDMADE COSMETICS|141414 ffffff 7ab040|Lush
Burger Fabriek|r|BURGERS|141414 f28a30 f28a30|
Burgerbar|r|WAGYU * ANGUS|141414 ffffff d0121a|
The Lebanese Sajeria|r|MANOUSHE|1a7a3c ffffff d0121a|
Mama Ducks Store|s|DUCKS|f5d000 141414 e36b12|
Casa Rosso|v|LIVE THEATER|8a0c1c ffd0d8 ff4a5a|
Ace & Tate|x|OPTICIEN|2a4a3a f4ead0 f4ead0|
Pearle|x|OPTICIENS|0a7ac0 ffffff ffffff|
Specsavers|x|OPTICIENS|00704a ffffff ffffff|
Hans Anders|x|OPTICIEN|e2001a ffffff ffffff|
Douglas|x|PARFUMERIE|7adac8 141414 141414|
Pancakes Amsterdam|r|PANNENKOEKEN|f4f0e4 1f3f9a d0121a|Pancakes Amsterdam Aan 't IJ
Tokyo Ramen Takeichi|r|RAMEN|d0121a ffffff ffffff|
Birkenstock|h|FOOTBEDS|1f3f9a ffffff ffffff|
Moleskine|q|NOTEBOOKS|141414 f4f0ec f4f0ec|
Decathlon|c|SPORT|3643ba ffffff ffffff|
Nike|c|JUST DO IT|141414 ffffff ffffff|
Adidas|c|ORIGINALS|ffffff 141414 141414|
Zara|c|MODE|ffffff 141414 141414|
Bershka|c|MODE|ffffff 141414 141414|
Mango|c|MODE|141414 ffffff ffffff|
COS|c|LONDON|f4f0ec 141414 141414|
Urban Outfitters|c|STREETWEAR|f4f0ec 141414 d0121a|
G-Star RAW|c|DENIM|141414 ffffff ffffff|G-Star Raw
Daily Paper|c|AMSTERDAM|141414 f4ead0 f4ead0|
The North Face|c|OUTDOOR|d0121a ffffff ffffff|
Pandora|j|JEWELLERY|f7e0e4 141414 141414|
Intertoys|q|SPEELGOED|d0121a ffe04a 1f5fae|
Odido|e|MOBIEL|ff7a00 ffffff ffffff|
Nespresso|y|BOUTIQUE|3a2418 e8d7b0 c8a050|
Dr. Martens|h|BOOTS|141414 f5d000 f5d000|
Louis Vuitton|c|MALLETIER A PARIS|3a2412 e8d7b0 c8a050|
Chanel|c|PARIS|0c0c0c ffffff ffffff|
Dior|c|PARIS|f4f0ec 141414 c8a050|
Cartier|j|JOAILLIERS|7a0c1c e8d7b0 c8a050|
Tiffany & Co.|j|NEW YORK|81d8d0 141414 ffffff|Tiffany & Company
Prada|c|MILANO|141414 ffffff ffffff|
Dolce & Gabbana|c|MILANO|0c0c0c e8d7b0 c8a050|
Jimmy Choo|h|LONDON|f4f0ec 141414 c8a050|
Oger|c|HEREN|14284a e8d7b0 c8a050|
Waterstones|q|BOOKS|141414 ffffff ffffff|
American Book Center|q|BOOKS|d0121a ffffff 1f3f9a|
Athenaeum|q|BOEKHANDEL * NIEUWSCENTRUM|1a3a2a f4ead0 c8a050|Athenaeum Boekhandel;Athenaeum Nieuwscentrum
@droog|q|DESIGN|ffffff 141414 141414|
Condomerie|s|HET GULDEN VLIES|f5d000 d0121a 1f3f9a|
Tony's Chocolonely|d|CHOCOLADE|d0121a ffffff 58b0d0|
Puccini Bomboni|d|CHOCOLADE|3a1c10 e8c070 c8a050|Puccini
Lanskroon|d|BANKETBAKKERIJ|f4ead0 6a2a1a c8a050|
De Bakkerswinkel|y|TAART * ONTBIJT|f4f0e4 3a5a3a c8a050|
Winkel 43|y|APPELTAART|1a3a2a f4ead0 c8a050|
Vleminckx|r|VLAAMS FRITESHUIS|f5c518 141414 d0121a|Vlaams Friethuis Vleminckx
Manneken Pis|r|HOLLAND'S NO 1 FRITES|d0121a ffffff f5c518|
The Pancake Bakery|r|PANNENKOEKEN|3a2418 f5c518 f5c518|
Pat's Poffertjes|r|POFFERTJES|f28a30 ffffff ffffff|
The Avocado Show|r|BRUNCH|f7b8d0 1a5a3a 7ab040|
Loetje|r|BIEFSTUK|141414 f4ead0 c8a050|
d'Vijff Vlieghen|r|ANNO 1939|1a2a22 e8d8a0 c8a050|
Sama Sebo|r|RIJSTTAFEL|7a3a14 f5c518 1a7a3c|
Hoppe|b|SINDS 1670|3a2418 f0dcb0 c8a050|
In 't Aepjen|b|SINDS 1519|2a1810 e8c070 c8a050|In't Aepjen
't Smalle|b|ANNO 1786|1a3a2a e8d8a0 c8a050|
Papeneiland|b|CAFE * 1642|2a1810 f0dcb0 c8a050|Café 't Papeneiland
Arendsnest|b|NEDERLANDS BIERPROEFLOKAAL|24301c e8d8a0 c8a050|
Wynand Fockink|b|PROEFLOKAAL * 1679|5a1420 e8c070 c8a050|
Cafe Luxembourg|y|SPUI|f4f0e4 24301c c8a050|Café Luxembourg
Cafe De Zwart|b|SPUI|141414 e8d8a0 c8a050|Café de Zwart
De Jaren|y|GRAND CAFE|ffffff 1f3f9a 1f3f9a|
Foodhallen|r|FOOD * DRINKS * FUN|141414 ffffff f5c518|Foodhallen Main Bar
Paradiso|v|MUSIC * CLUB|1a0c2a f5c518 e5186f|
Melkweg|v|LIVE * CLUB|141414 ffffff 58b0d0|
Escape|v|CLUB|0c0c14 58f0d0 e5186f|
Club AIR|v|CLUB|0c0c14 ffffff 58b0d0|Air
Chin Chin Club|v|CLUB * BAR|8a1a1a f5d000 ff4a4a|
Jimmy Woo|v|CLUB|0c0c0c d0121a d0121a|
Bitterzoet|v|CLUB * LIVE|1a1a24 f28a30 f28a30|
Bourbon Street|v|LIVE BLUES|1a1a2a f5c518 d0121a|Bourbon Street Music Club
Boom Chicago|t|COMEDY|d0121a ffffff f5c518|
Excalibur|b|ROCK CAFE|141414 d0121a d0121a|
Old Sailor|b|BAR|14306a ffffff f5c518|
Moulin Rouge|v|THEATER|8a0c1c ffe0a0 ff4a4a|
Bananenbar|v|BAR|141414 f5d000 f5d000|
Sex Palace|v|PEEP SHOW|d0121a ffffff ff70d0|Sex Palace Peep Show
Erotic Discount|v|SHOP|e5186f ffffff ffe04a|Erotic Discount Centre;Erotic Outlet;Erotic Shop;Erotic Lifestyle Shop
The Dungeon|t|AMSTERDAM|141414 d0121a d0121a|
Casino City|v|SPEELAUTOMATEN|1a1a5a ffe04a e5186f|
Lucky Jack|v|CASINO|8a0c1c ffe04a ffe04a|
"""
# group: OSM kinds (or a cuisine) | trade letter | boards "NAME/line under it", ...
TRADES = """
super: convenience,supermarket,greengrocer,kiosk | g | AVONDWINKEL/TOT 1 UUR OPEN, SUPERMARKT/VERS * DAGELIJKS, GROENTE & FRUIT/ELKE DAG VERS, BUURTSUPER/BROOD * ZUIVEL
pub: pub | b | CAFE DE HOEK/BIER * BORREL, BIERCAFE/20 VAN DE TAP, HET BRUINE CAFE/SINDS 1898, EETCAFE DE BUURT/DAGHAP * BIER, CAFE DE SLUIS/TERRAS AAN HET WATER
bar: bar,wine_bar | b | COCKTAILBAR/TOT 3 UUR, WIJNBAR/WIJN * KAASPLANK, SPORTBAR/LIVE VOETBAL, BORRELBAR/BITTERBALLEN
cafe: cafe,coffee,tea,coffee;tea | y | ESPRESSOBAR/KOFFIE * TAART, LUNCHROOM/BROODJES * SOEP, KOFFIEBRANDERIJ/VERS GEBRAND, THEEHUIS/THEE * SCONES, LUNCH & KOFFIE/OM MEE TE NEMEN, ONTBIJTBAR/PANCAKES * EGGS
italian: italian,italian_pizza,pasta | r | TRATTORIA/PASTA * VINO, RISTORANTE/CUCINA ITALIANA, OSTERIA/PASTA FRESCA
pizza: pizza | p | PIZZERIA/HOUTOVEN, PIZZA AL TAGLIO/PER PUNT
asian: asian,chinese,korean,vietnamese,ramen | r | NOODLE BAR/WOK * SOEP, CHINEES RESTAURANT/DIM SUM, PHO HUIS/VIETNAMEES, KOREAN BBQ/BIBIMBAP
japanese: japanese,sushi | r | SUSHI BAR/SUSHI * SAKE, IZAKAYA/YAKITORI
thai: thai | r | THAI RESTAURANT/PAD THAI * CURRY, THAIS EETHUIS/AFHALEN
indo: indonesian,surinamese,regional | r | RIJSTTAFEL/INDONESISCH, WARUNG/ROTI * NASI, SURINAAMS EETHUIS/BROODJE POM
indian: indian,nepalese | r | TANDOORI/INDIAAS * CURRY, CURRY HOUSE/INDIAAS
steak: argentinian,steak_house,burger | r | STEAKHOUSE/VAN DE GRILL, BURGER BAR/BURGERS * FRIET, GRILLROOM/STEAK * RIBS
mexican: mexican,spanish,tapas | r | TAPAS BAR/SANGRIA, TAQUERIA/TACOS * MARGARITA, BODEGA/TAPAS * VINO
kebab: kebab,lebanese,turkish,middle_eastern,greek,falafel | r | SHOARMA/KEBAB * FALAFEL, FALAFEL/VEGETARISCH, GRIEKSE TAVERNE/GYROS * OUZO, TURKSE PIZZA/DONER * DURUM
dutch: dutch,pancake,french,seafood,fish,international,mediterranean,restaurant | r | PANNENKOEKENHUIS/ZOET * HARTIG, VISRESTAURANT/MOSSELEN * OESTERS, BRASSERIE/LUNCH * DINER, RESTAURANT/KEUKEN TOT 22 UUR, BISTRO/PLAT DU JOUR, RESTAURANT DE GRACHT/DINER, HAPPY GREEN/VEGAN KEUKEN
snack: friture,fries,sandwich,chicken,fast_food,salad,donut | r | SNACKBAR/KROKET * FRIET, VLAAMSE FRITES/MET MAYO, BROODJESZAAK/BELEGDE BROODJES, FRIETHUIS/VERSE FRIET
clothes: clothes,boutique,fashion_accessories | c | DAMESMODE/NIEUWE COLLECTIE, HERENMODE/PAKKEN * HEMDEN, VINTAGE/TWEEDEHANDS, JEANS/DENIM, BOETIEK/MODE * SIERADEN, STREETWEAR/SNEAKERS * CAPS, KINDERKLEDING/0-12 JAAR, SHOWROOM/MADE IN AMSTERDAM
gift: gift,ticket,tourist,party,variety_store | s | HOLLAND SHOP/SOUVENIRS * GIFTS, DELFTS BLAUW/TEGELS * VAZEN, CADEAUWINKEL/KAARTEN * GIFTS, TICKETS & TOURS/BOAT * BUS * MUSEUM, TULPENWINKEL/BOLLEN * GIFTS, T-SHIRTS/3 VOOR 20
hair: hairdresser,barber,hairdresser_supply | n | BARBERSHOP/FADE * SHAVE, HAARSTUDIO/DAMES * HEREN, KAPSALON/ZONDER AFSPRAAK
beauty: beauty,massage,cosmetics,nails | n | NAGELSTUDIO/MANICURE * GEL, SCHOONHEIDSSALON/HUID * MASSAGE, THAISE MASSAGE/60 MIN
jewel: jewelry,watches | j | JUWELIER/GOUD * ZILVER, HORLOGES/REPARATIE, DIAMANTEN/SLIJPERIJ, ZILVERSMID/HANDWERK
shoes: shoes,shoe_repair,leather,bag | h | SCHOENEN/DAMES * HEREN, SNEAKERS/LIMITED, LEDERWAREN/TASSEN * KOFFERS, HAKKENBAR/SLEUTELS
bake: bakery,pastry | d | BAKKERIJ/WARM BROOD, PATISSERIE/TAART * CROISSANTS, STROOPWAFELS/VERS GEBAKKEN, DESEMBAKKER/AMBACHTELIJK
sweet: confectionery,chocolate,ice_cream,nuts | d | CHOCOLATERIE/BONBONS, SNOEPWINKEL/DROP * ZUURTJES, IJSSALON/SCHEPIJS, GELATERIA/16 SMAKEN
cheese: cheese,deli,butcher,seafood,spices,health_food,peanut_butter | d | KAASHANDEL/BOERENKAAS, DELICATESSEN/HAM * OLIJVEN, SLAGERIJ/KEURSLAGER, HARING/VISHANDEL, NATUURWINKEL/BIOLOGISCH
bike: bicycle,rental,car_repair | m | FIETSENMAKER/REPARATIE, RENT A BIKE/PER DAG, FIETSENWINKEL/NIEUW * OCCASION, BIKE RENTAL/EUR 10 A DAY
book: books,stationery,newsagent,copyshop,art_supplies | q | ANTIQUARIAAT/OUDE BOEKEN, KANTOORBOEKHANDEL/PAPIER * PENNEN, STRIPWINKEL/COMICS, COPYSHOP/PRINT * SCAN, KIOSK/KRANTEN
home: interior_decoration,furniture,houseware,lighting,kitchen,bed,fabric,curtain,carpet,flooring,garden_centre | q | WOONWINKEL/DESIGN * LICHT, MEUBELS/VINTAGE DESIGN, KOOKWINKEL/PANNEN * MESSEN, STOFFENWINKEL/PER METER, LAMPEN/VERLICHTING
art: art,antiques,frame,craft,artgallery,gallery,pottery | q | GALERIE/MODERNE KUNST, ANTIEK/INKOOP * VERKOOP, LIJSTENMAKER/OP MAAT, ATELIER/KERAMIEK, KUNSTHANDEL/SCHILDERIJEN
optic: optician,sunglasses,hearing_aids | x | OPTICIEN/OOGMETING, BRILLEN/MONTUREN
chem: chemist,pharmacy,perfumery,nutrition_supplements | x | DROGIST/VERZORGING, APOTHEEK DE GAPER/RECEPTEN, PARFUMERIE/GEUREN
fit: fitness_centre,sports,outdoor | x | SPORTSCHOOL/FITNESS, YOGASTUDIO/LESSEN, SPORTWINKEL/VOETBAL * TENNIS
tattoo: tattoo,piercing | n | TATTOO SHOP/WALK-INS WELCOME, TATTOO & PIERCING/CUSTOM
flower: florist,plant | g | BLOEMENHUIS/BOEKETTEN, BLOEMEN & PLANTEN/TULPEN * ROZEN
wine: alcohol,wine,beverages | b | WIJNHANDEL/PROEVERIJ, SLIJTERIJ/WIJN * JENEVER, BIERWINKEL/300 SOORTEN
smart: smartshop,headshop,growshop,drug_paraphernalia,e-cigarette,tobacco,marihuana | s | SMARTSHOP/HERBS * GIFTS, HEADSHOP/PIPES * PAPERS, TABAK & VAPE/SIGAREN, SEED SHOP/GROW
music: music,musical_instrument,video_games,games,toys,collector,anime,camera | e | PLATENZAAK/LP * CD, GITAREN/REPARATIE, SPEELGOED/HOUT * BLOKKEN, GAMESHOP/RETRO, CAMERAWINKEL/ANALOOG
phone: mobile_phone,electronics,computer,telecommunication,repair,appliance | e | PHONE REPAIR/KLAAR IN 30 MIN, TELEFOONWINKEL/SIM * HOESJES, COMPUTERS/REPARATIE
wash: laundry,dry_cleaning,tailor,sewing | l | WASSERETTE/ZELFBEDIENING, KLEERMAKER/VERMAAK, STOMERIJ DE ZWAAN/1 DAG KLAAR
club: nightclub,casino,adult_gaming_centre,amusement_arcade,cinema,theatre | v | DISCOTHEEK/TOT 5 UUR, KARAOKE BAR/TOT LAAT, SPEELHAL/AUTOMATEN, THEATERCAFE/VOORSTELLINGEN, MUSIC BAR/LIVE
red: erotic,stripclub,brothel | v | LIVE SHOW/CONTINUOUS, PEEP SHOW/2 EURO, REVUE THEATER/SINCE 1970, 18+ SHOP/GIFTS * LEATHER, NIGHT BAR/DJ * COCKTAILS, CABARET/OPEN LATE
office: bank,money,travel_agency,estate_agent,pet,yes,vacant,hardware,doityourself,paint,locksmith,department_store,second_hand,photo | o | MAKELAAR/KOOP * HUUR, REISBUREAU/VLIEGTICKETS, IJZERHANDEL/VERF * SLOTEN, DIERENWINKEL/VOER * MANDEN, KRINGLOOP/TWEEDE KANS, UITZENDBUREAU/WERK
"""
PAL = [("0d5c36", "f4ead0", "c8a050"), ("16223a", "e8d8a0", "a8481f"), ("f4f0e4", "24301c", "7ab040"), ("7a1420", "f4ead0", "c8a050"), ("141414", "f4f0ec", "f28a30"),
       ("f5c518", "141414", "d0121a"), ("1f3f9a", "ffffff", "f5c518"), ("5a3418", "f0dcb0", "c8a050"), ("f7b8d0", "6a2a3a", "ffffff"), ("1a5a5a", "f4ead0", "f5c518"),
       ("d8d0c0", "1c2a4a", "a8481f"), ("8a4a1a", "fff6e0", "f5c518"), ("2f8fd0", "ffffff", "ffffff"), ("4a2a5a", "f0dcb0", "e8a0c0"), ("ffffff", "141414", "d0121a")]
RED = [("8a0c1c", "ffd0d8", "ff4a5a"), ("1a0c14", "ff5a7a", "ff5a7a"), ("e5186f", "ffffff", "ffe04a"), ("1a0c2a", "ffd0ff", "e5186f"), ("c21d1d", "ffe04a", "ffffff"), ("0c0c14", "58f0d0", "e5186f")]


def main():
    q = lambda s: '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
    src = open(D("src/gtams.cpp")).read()
    s0 = src.index("static const std::vector<Fascia> &fascias()")
    have = set(re.findall(r"\{'\w', \"([^\"]+)\",", src[s0 : src.index("NYC", s0) if "NYC" in src[s0 : s0 + 40000] else s0 + 40000]))
    haveK = {key(n): n for n in have}
    alias = {key("Albert Heijn to go"): "AH to go", key("KIKO Milano"): "KIKO", key("Pathé"): "Pathe", key("Hermès"): "Hermes", key("Hugo Boss"): "BOSS"}
    boards, names = [], dict(haveK)
    for i, l in enumerate(x for x in NAMED.strip().split("\n")):
        name, trade, sub, col, rest = l.split("|", 4)
        if key(name) not in haveK:
            bg, fg, trim = col.split()
            boards.append(f"{{'{trade}', {q(name)}, {q(sub)}, 0x{bg}, 0x{fg}, 0x{trim}, {(2, 0, 5, 1)[i % 4]}, {(1, 5, 2, 1, 0)[i % 5]}}}")
            names[key(name)] = name
        for a in rest.split(";"):
            if a: names[key(a)] = names[key(name)]
    names.update(alias)
    group, first, lines, cuisine = {}, [], [], {}
    for g, l in enumerate(TRADES.strip().split("\n")):
        head, letter, names_ = [x.strip() for x in l.split("|")]
        gname, kinds = head.split(":")
        for k in kinds.split(","): group[k.strip()] = g
        first.append(len(lines))
        for j, b in enumerate(names_.split(", ")):
            n, s = b.split("/")
            bg, fg, trim = RED[j % 6] if gname == "red" else PAL[(g * 4 + j * 7 + len(n)) % len(PAL)]
            lines.append(f"{{'{letter}', {q(n)}, {q(s)}, 0x{bg}, 0x{fg}, 0x{trim}, {(g + j * 2) % 6}, {(g * 2 + j) % 6}}}")
    first.append(len(lines))
    RG = next(i for i, l in enumerate(TRADES.strip().split("\n")) if l.startswith("red:"))
    # addresses
    P = D("data/gtams/retail_placements.json")
    was = json.load(open(P))
    # Every row survives a re-run (user, 2027-01-01): keeping only non-osm rows here once deleted
    # 18 real shops the current NAMED table no longer lists, and cloned a story-owned brand onto an
    # unverified OSM node. A longer map never renames or drops an old shop.
    rows = list(was)
    canon = lambda b: names.get(key(b), b)
    at = [(canon(r["brand"]), r["x"], r["z"]) for r in rows]
    trades, added = [], Counter()
    inNM = lambda x, z: NIEUWMARKT[0] < x < NIEUWMARKT[1] and NIEUWMARKT[2] < z < NIEUWMARKT[3]
    FOOD = {"supermarket", "convenience"}
    supers = [(r["x"], r["z"]) for r in rows if canon(r["brand"]) in ("Albert Heijn", "ALBERT HEIJN", "AH to go", "Jumbo", "Jumbo City", "SPAR city")]
    for kind, name, brand, street, no, pc, x, z, cui in OSM:
        if kind == "cannabis": continue
        b = names.get(key(name)) or names.get(key(brand)) if key(name) or key(brand) else None
        if b and not inNM(x, z):
            if any(n == b and (px - x) ** 2 + (pz - z) ** 2 < 45**2 for n, px, pz in at): continue
            # A story-owned brand (a hand-placed kitchen, hotel or named board) keeps its boards where
            # they were placed: OSM must not clone the same name onto another node across the city.
            if any(r.get("brand") == b and r.get("src") != "osm" for r in rows): continue
            at.append((b, x, z)); added[b] += 1
            if kind in FOOD: supers.append((x, z))
            rows.append({"id": f"osm-{key(b)}-{int(-x)}-{int(z)}", "brand": b, "address": ascii_(f"{street} {no}".strip()) or "Amsterdam", "sign": b, "x": x, "z": z,
                         "inside": 1, "coverage": "current_slice", "status": 0, "street": ascii_(street), "keep": True, "src": "osm"})
            continue
        g = None
        if kind in ("restaurant", "fast_food"):
            g = next((group[c] for c in cui.split(";") if c in group), None)
        g = group.get(kind) if g is None else g
        if g is not None: trades.append((x, z, g))
    # Nobody should walk more than ~250 m to a supermarket (user, 2026-12-30): where the real map leaves a gap, the
    # biggest gap first, a corner shop there becomes an Albert Heijn or a Jumbo.
    extra = 0
    while True:
        far = [(min((x - a) ** 2 + (z - b) ** 2 for a, b in supers), x, z) for x, z, g in trades if not inNM(x, z)]
        d, x, z = max(far)
        if d < 250**2: break
        b = "Jumbo" if extra % 4 == 3 else "Albert Heijn"
        supers.append((x, z)); extra += 1
        rows.append({"id": f"fill-{key(b)}-{int(-x)}-{int(z)}", "brand": b, "address": "Amsterdam", "sign": b, "x": x, "z": z, "inside": 1, "coverage": "current_slice",
                     "status": 0, "street": "", "keep": True, "src": "osm", "note": "game liberty: fills a gap between supermarkets"})
    json.dump(rows, open(P, "w"), indent=1, ensure_ascii=False); open(P, "a").write("\n")
    trades.sort()
    with open(D("src/gtams/boards_data.inc"), "w") as f:
        f.write("// Generated by tools/bake_gtams_boards.py. Do not edit by hand. Businesses: OpenStreetMap contributors (ODbL).\n")
        f.write("// GTAMS_BOARDS: named places first, then the trade boards by group; GTAMS_TRADE_AT[g]..[g+1] is group g.\n")
        f.write("#define GTAMS_BOARDS \\\n  " + ", \\\n  ".join(boards + lines) + "\n")
        f.write(f"static const int GTAMS_BOARDS_NAMED = {len(boards)}, GTAMS_TRADE_RED = {RG};\n")
        f.write("static const int16_t GTAMS_TRADE_AT[] = {" + ", ".join(map(str, first)) + "};\n")
        f.write("// What the real businesses are, sorted by x: decimetre-free metres, group.\nstruct GtamsTrade { int16_t x, z; uint8_t g; };\n")
        f.write("static const GtamsTrade GTAMS_TRADES[] = {\n")
        for i in range(0, len(trades), 12): f.write("  " + " ".join(f"{{{round(x)}, {round(z)}, {g}}}," for x, z, g in trades[i : i + 12]) + "\n")
        f.write(f"}};\nstatic const int GTAMS_TRADES_N = {len(trades)};\n")
    unused = [l.split("|")[0] for l in NAMED.strip().split("\n") if key(l.split("|")[0]) not in haveK and not added[names[key(l.split('|')[0])]]]
    print(f"{len(boards)} named boards, {len(lines)} trade boards, {sum(added.values())} rows at real addresses, {extra} supermarkets in gaps, {len(trades)} trades")
    print("supermarkets:", {k: v for k, v in Counter(canon(r['brand']) for r in rows).items() if k in ('Albert Heijn', 'ALBERT HEIJN', 'AH to go', 'Jumbo', 'Jumbo City', 'Dirk', 'Lidl', 'Vomar', 'Ekoplaza', 'SPAR city', 'Sterk')})
    print("boards without an address:", unused)


main()
