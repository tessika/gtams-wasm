#!/usr/bin/env python3
"""Bake GTAMS coffeeshop locations for later inclusion.

Sources, merged in this order:
  1. OpenStreetMap Overpass: shop=cannabis, plus cafe/pub nodes whose tags
     clearly identify a cannabis coffeeshop.
  2. Gemeente Amsterdam horeca exploitatievergunning rows with zaakSpecificatie
     Coffeeshop, including RD coordinates.
  3. Gemeente Amsterdam gedooglijst addresses (2026).
  4. Amsterdam Coffeeshop Directory type page and shop-history chart. Type icons
     separate cannabis coffeeshops from bars, smartshops, headshops, and growshops.
  5. PDOK Locatieserver, used only to geocode addresses that still lack a point.

Output:
  data/gtams/coffeeshops_src.json   raw source cache
  data/gtams/coffeeshops.json       canonical table
  src/gtams/shops.inc               generated C++ table (do not include from
                                    gridlock.cpp until a later shops pass)
  data/gtams/shops/*.json           one sign/facade descriptor per shop

This baker does not edit the engine, kit, story, web, or MAP bounds.
"""
from __future__ import annotations

import json
import math
import os
import re
import time
import unicodedata
import urllib.parse
import urllib.request
from collections import defaultdict
from html.parser import HTMLParser

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CACHE_DIR = os.path.join(ROOT, "data", "gtams")
SRC_CACHE = os.path.join(CACHE_DIR, "coffeeshops_src.json")
OUT_JSON = os.path.join(CACHE_DIR, "coffeeshops.json")
OUT_INC = os.path.join(ROOT, "src", "gtams", "shops.inc")
DESC_DIR = os.path.join(CACHE_DIR, "shops")
README = os.path.join(DESC_DIR, "README.md")

# Same origin and projection as tools/bake_gtams_a01.py.
LAT0 = 52.37273788629033
LON0 = 4.900350012096773
UA = "GTAMS-dev/0.1 (local bake)"

MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -320.0, 320.0, -340.0, 360.0

# Coverage: locked growth districts plus a short fringe. Distant city parts
# (Noord, Sloterdijk, Zuidoost, Buitenveldert, Osdorp) stay out.
COVER_LAT0, COVER_LAT1 = 52.341, 52.394
COVER_LON0, COVER_LON1 = 4.846, 4.932
SKIP_POSTCODE_PREFIX = ("102", "103", "104", "1059", "106", "108", "1094", "1095", "110")

STATUS_OPEN = 0
STATUS_CLOSED = 1
STATUS_UNKNOWN = 2
STATUS_NAME = {0: "open", 1: "closed", 2: "unknown"}

OVERPASS_QUERY = """
[out:json][timeout:70];
(
  nwr["shop"="cannabis"](52.341,4.846,52.394,4.932);
  nwr["amenity"="cannabis"](52.341,4.846,52.394,4.932);
  nwr["cuisine"="soft_drugs"](52.341,4.846,52.394,4.932);
  nwr["cuisine"="cannabis_coffee_shop"](52.341,4.846,52.394,4.932);
  nwr["disused:shop"="cannabis"](52.341,4.846,52.394,4.932);
);
out center tags;
""".strip()

# Official 2026 gedooglijst addresses. Names come from permits and directories.
GEDOOGLIJST = [
    ("ACHILLESSTRAAT", "104", "", "1076 RH"),
    ("ADMIRAAL DE RUIJTERWEG", "104", "", "1056 GP"),
    ("AMSTEL", "8", "H", "1017 AA"),
    ("AMSTEL", "36", "H", "1017 AB"),
    ("AMSTELDIJK", "139", "", "1079 LE"),
    ("AMSTELSTRAAT", "35", "", "1017 DA"),
    ("AMSTELVEENSEWEG", "61", "", "1075 VV"),
    ("AMSTELVEENSEWEG", "1160", "", "1081 JW"),
    ("BAARSJESWEG", "239", "", "1058 AA"),
    ("BALBOASTRAAT", "19", "", "1057 VT"),
    ("BALTHASAR FLORISZSTRAAT", "10", "", "1071 VC"),
    ("BARENTSZSTRAAT", "130", "", "1013 NS"),
    ("BEURSSTRAAT", "27", "", "1012 JV"),
    ("BINNEN ORANJESTRAAT", "9", "H", "1013 HZ"),
    ("BONAIRESTRAAT", "78", "", "1058 XL"),
    ("BOS EN LOMMERWEG", "163", "", "1055 DS"),
    ("BROUWERSGRACHT", "137", "H", "1015 GE"),
    ("BROUWERSGRACHT", "11", "H", "1015 GA"),
    ("BUIKSLOTERMEERPLEIN", "389", "", "1025 XE"),
    ("CHASSESTRAAT", "4", "", "1057 JD"),
    ("COENHAVENWEG", "26", "", "1013 BL"),
    ("CZAAR PETERSTRAAT", "122", "H", "1018 PV"),
    ("DANIEL STALPERTSTRAAT", "78", "", "1072 XK"),
    ("DAPPERSTRAAT", "2", "", "1093 BT"),
    ("DE CLERCQSTRAAT", "30", "", "1052 NE"),
    ("DERDE OOSTERPARKSTRAAT", "73", "", "1091 JV"),
    ("EERSTE BLOEMDWARSSTRAAT", "2", "H", "1016 KS"),
    ("EERSTE OOSTERPARKSTRAAT", "47", "", "1091 GV"),
    ("EERSTE VAN DER HELSTSTRAAT", "70", "", "1072 NZ"),
    ("ELANDSGRACHT", "3", "", "1016 TM"),
    ("FREDERIK HENDRIKSTRAAT", "69", "", "1052 HL"),
    ("FREDERIK HENDRIKSTRAAT", "123", "", "1052 HP"),
    ("GELDERSEKADE", "54", "H", "1012 BK"),
    ("GELDERSEKADE", "2", "H", "1012 BH"),
    ("GERARD DOUSTRAAT", "188", "", "1073 XA"),
    ("GERARD DOUSTRAAT", "85", "", "1072 VN"),
    ("GILLIS VAN LEDENBERCHSTRAAT", "135", "", "1052 VE"),
    ("GOVERT FLINCKSTRAAT", "323", "", "1074 CB"),
    ("GRAVENSTRAAT", "9", "", "1012 NL"),
    ("HAARLEMMERSTRAAT", "102", "H", "1013 EW"),
    ("HAARLEMMERSTRAAT", "44", "", "1013 ES"),
    ("HAARLEMMERSTRAAT", "64", "H", "1013 ET"),
    ("HAARLEMMERSTRAAT", "6", "", "1013 ER"),
    ("HAARLEMMERSTRAAT", "63", "H", "1013 EK"),
    ("HALVEMAANSTEEG", "1", "", "1017 CR"),
    ("HALVEMAANSTEEG", "5", "", "1017 CR"),
    ("HANDBOOGSTRAAT", "29", "H", "1012 XM"),
    ("HARINGPAKKERSSTEEG", "3", "", "1012 LR"),
    ("HEISTEEG", "6", "", "1012 WC"),
    ("HEKELVELD", "7", "I", "1012 SN"),
    ("HEMONYSTRAAT", "16", "", "1074 BP"),
    ("HERENGRACHT", "133", "H", "1015 BG"),
    ("HETTENHEUVELWEG", "35", "", "1101 BM"),
    ("HOEKENRODE", "14B", "", "1102 BR"),
    ("HOOFDWEG", "174", "", "1057 DC"),
    ("HOOFDWEG", "226", "", "1057 DG"),
    ("HUDSONSTRAAT", "156", "", "1057 ST"),
    ("HUDSONSTRAAT", "138", "", "1057 SR"),
    ("HUMBERWEG", "2", "", "1043 AC"),
    ("JAN HANZENSTRAAT", "109", "", "1053 SN"),
    ("JAN PIETER HEIJESTRAAT", "82", "", "1053 GS"),
    ("JAN PIETER HEIJESTRAAT", "96", "", "1053 GT"),
    ("JAN VAN GALENSTRAAT", "285", "", "1056 CA"),
    ("JAVASTRAAT", "104", "", "1094 HN"),
    ("JONGE ROELENSTEEG", "12", "H", "1012 PL"),
    ("KERKSTRAAT", "51", "H", "1017 GC"),
    ("KERKSTRAAT", "39", "", "1017 GB"),
    ("KLOVENIERSBURGWAL", "4", "H", "1012 CT"),
    ("KLOVENIERSBURGWAL", "60", "H", "1012 CX"),
    ("KLOVENIERSBURGWAL", "62", "H", "1012 CX"),
    ("KLOVENIERSBURGWAL", "42", "A", "1012 CW"),
    ("KNOLLENDAMSTRAAT", "5", "", "1013 TL"),
    ("KORTE KONINGSSTRAAT", "2", "", "1011 GA"),
    ("KORTE LEIDSEDWARSSTRAAT", "77", "", "1017 PW"),
    ("KORTE LEIDSEDWARSSTRAAT", "145", "", "1017 PZ"),
    ("KRUGERPLEIN", "22", "", "1091 KZ"),
    ("LANGEBRUGSTEEG", "7", "A", "1012 GB"),
    ("LEIDSEPLEIN", "17", "", "1017 PS"),
    ("LODEWIJK VAN DEYSSELSTRAAT", "37", "", "1064 HL"),
    ("MARNIXSTRAAT", "92", "H", "1015 VZ"),
    ("MARNIXSTRAAT", "194", "H", "1016 TJ"),
    ("MARNIXSTRAAT", "383", "O", "1016 XR"),
    ("MARNIXSTRAAT", "333", "H", "1016 TC"),
    ("MARNIXSTRAAT", "74", "H", "1015 VX"),
    ("MEER EN VAART", "177", "B", "1068 LA"),
    ("MOLUKKENSTRAAT", "581", "", "1095 BJ"),
    ("NASSAUKADE", "33", "", "1052 CK"),
    ("NIASSTRAAT", "1", "", "1095 TS"),
    ("NIEUWE HERENGRACHT", "71", "", "1011 RR"),
    ("NIEUWE NIEUWSTRAAT", "32", "H", "1012 NH"),
    ("NIEUWEZIJDS VOORBURGWAL", "132", "", "1012 SH"),
    ("NIEUWMARKT", "14", "H", "1012 CR"),
    ("NIEUWMARKT", "4", "A", "1012 CR"),
    ("NIEUWMARKT", "12", "H", "1012 CR"),
    ("OOIEVAARSWEG", "10", "", "1021 GZ"),
    ("ORTELIUSSTRAAT", "193", "", "1056 NP"),
    ("OUDE LELIESTRAAT", "2", "", "1015 AW"),
    ("OUDEBRUGSTEEG", "26", "", "1012 JP"),
    ("OUDEBRUGSTEEG", "27", "H", "1012 JN"),
    ("OUDEZIJDS VOORBURGWAL", "250", "H", "1012 GK"),
    ("OUDEZIJDS VOORBURGWAL", "189", "", "1012 EE"),
    ("OUDEZIJDS VOORBURGWAL", "36", "H", "1012 GD"),
    ("OUDEZIJDS VOORBURGWAL", "191", "", "1012 EW"),
    ("OUDEZIJDS VOORBURGWAL", "220", "", "1012 GJ"),
    ("OUDEZIJDS VOORBURGWAL", "88", "H", "1012 GG"),
    ("OVERTOOM", "342", "", "1054 JE"),
    ("OVERTOOM", "451", "", "1054 KH"),
    ("PAPAVERWEG", "2", "", "1032 KH"),
    ("PIETER VLAMINGSTRAAT", "286", "", "1093 AK"),
    ("PRETORIUSSTRAAT", "67", "", "1092 GB"),
    ("PRINS HENDRIKKADE", "89", "", "1012 AE"),
    ("PRINSENGRACHT", "476", "H", "1017 KG"),
    ("PRINSENGRACHT", "312", "H", "1016 HX"),
    ("PRINSENGRACHT", "480", "H", "1017 KG"),
    ("RAADHUISSTRAAT", "8", "", "1016 DE"),
    ("REGULIERSDWARSSTRAAT", "29", "", "1017 BJ"),
    ("REGULIERSDWARSSTRAAT", "70", "H", "1017 BN"),
    ("REGULIERSDWARSSTRAAT", "6", "", "1017 BM"),
    ("REGULIERSGRACHT", "27", "H", "1017 LK"),
    ("REGULIERSSTEEG", "2", "", "1017 CP"),
    ("REMBRANDTPLEIN", "24", "", "1017 CV"),
    ("ROETERSSTRAAT", "12", "H", "1018 WD"),
    ("ROSMARIJNSTEEG", "9", "", "1012 RP"),
    ("ROZENGRACHT", "139", "", "1016 LV"),
    ("ROZENGRACHT", "1", "H", "1016 LP"),
    ("RUSLAND", "16", "", "1012 CL"),
    ("RUYSDAELKADE", "145", "", "1072 AR"),
    ("SINGEL", "387", "H", "1012 WN"),
    ("SINGEL", "12", "H", "1013 GA"),
    ("SINGEL", "14", "H", "1013 GA"),
    ("SINT ANTONIESBREESTRAAT", "71", "", "1011 HB"),
    ("SINT ANTONIESBREESTRAAT", "77", "", "1011 HB"),
    ("SPAARNDAMMERDIJK", "9", "", "1013 ZM"),
    ("SPUISTRAAT", "118", "", "1012 VA"),
    ("SPUISTRAAT", "80", "H", "1012 TX"),
    ("SPUISTRAAT", "260", "H", "1012 VW"),
    ("SPUISTRAAT", "222", "H", "1012 VT"),
    ("STADIONKADE", "107", "", "1076 BN"),
    ("SURINAMESTRAAT", "7", "", "1058 GJ"),
    ("THORBECKEPLEIN", "28", "", "1017 CS"),
    ("TOLSTRAAT", "91", "", "1074 VG"),
    ("TT VASUMWEG", "4c", "", "1033 SC"),
    ("TWEEDE JAN VAN DER HEIJDENSTRAAT", "43", "", "1072 TJ"),
    ("TWEEDE JAN VAN DER HEIJDENSTRAAT", "79", "", "1074 XS"),
    ("TWEEDE LAURIERDWARSSTRAAT", "44", "H", "1016 RB"),
    ("TWEEDE NASSAUSTRAAT", "1", "", "1052 BJ"),
    ("UTRECHTSESTRAAT", "21", "", "1017 VH"),
    ("UTRECHTSESTRAAT", "14", "H", "1017 VN"),
    ("VAN BOETZELAERSTRAAT", "31", "", "1051 CT"),
    ("VAN DER HELSTPLEIN", "8", "", "1072 PH"),
    ("VAN HOGENDORPSTRAAT", "201", "", "1051 CA"),
    ("VAN OSTADESTRAAT", "290", "", "1073 TW"),
    ("VAN WOUSTRAAT", "87", "", "1074 AE"),
    ("VAN WOUSTRAAT", "193", "", "1074 AN"),
    ("VAN WOUSTRAAT", "147", "", "1074 AJ"),
    ("VECHTSTRAAT", "9", "", "1078 RE"),
    ("VECHTSTRAAT", "63", "", "1079 JA"),
    ("WATERLANDPLEIN", "7", "", "1024 LL"),
    ("WATERLOOPLEIN", "345", "", "1011 PG"),
    ("WESTERSTRAAT", "121", "H", "1015 LZ"),
    ("WITTE DE WITHSTRAAT", "106", "", "1057 ZG"),
    ("WITTE DE WITHSTRAAT", "30", "", "1057 XZ"),
    ("WOESTDUINSTRAAT", "76", "", "1058 TJ"),
    ("ZEEBURGERDIJK", "33", "", "1093 SL"),
    ("ZIESENISKADE", "22", "", "1017 RT"),
    ("ZOUTSTEEG", "14", "", "1012 LX"),
]

# Trading names for municipal company names and directory aliases.
TRADING_NAMES = {
    "rock it b.v.": "Rock-It",
    "coffeeshop rock-it": "Rock-It",
    "coffeeshop de jolly joker": "The Jolly Joker",
    "the jolly joker": "The Jolly Joker",
    "coffee shop green place": "Green Place",
    "green place": "Green Place",
    "coffeeshop solo": "Solo",
    "coffeeshop solo": "Solo",
    "goa": "Goa",
    "the greenhouse effect": "Tyson 2.0 Nieuwmarkt",
    "tyson 2.0 amsterdam": "Tyson 2.0",
    "penultimate consultancy ii b.v.": "Greenhouse Namaste",
    "penultimate v b.v. greenhouse centrum": "Greenhouse Centrum",
    "penultimate iv/greenhouse": "Greenhouse Tolstraat",
    "wilvri coffee-shops b.v.": "The Bulldog No. 90",
    "the bulldog b.v.": None,  # resolved by address
    "rick's juice bar bv": "Rick's Coffeeshop",
    "cafe city hall bv / prix d'ami": "Prix d'Ami",
    "mediterranee": "Mediterrane",
    "sativa amsterdam": "Sativa",
    "de tweede kamer": "Tweede Kamer",
    "strain hunters amsterdam": "Greenhouse Strain Hunters",
    "de dampkring": "De Dampkring",
    "coffeeshop amsterdamned": "Green Place Haarlemmerstraat",
    "dampkring": "Amsterdam Genetics",
    "green house": "Greenhouse Cookies",
    "barney's coffeeshop": "Barney's Coffeeshop",
    "coffeeshop the store": "The Plug Store",
    "coffeeshop relax centrum": "Relax",
    "coffeeshop baba": "The Plug Westerdok",
    "ying yang": "Yin Yang",
    "grey area coffeeshop": "Grey Area",
    "amnesia": "Amnesia",
    "siberie b.v.": "Siberie",
    "coffeeshop 137": "7th Heaven",
    "the spirit": "Spirit",
    "t keteltje": "'t Keteltje",
    "bronx": "Bronx",
    "coffeeshop rock-land": "Rockland",
    "la tertulia": "La Tertulia",
    "paradox": "Paradox",
    "flower power": "Flower Power",
    "km 139 b.v.": "Flower Power",
    "coffeeshop sanementereng": "Jollygood",
    "tha dogg house": "Tha Dogg House",
    "coffeeshop 1e hulp": "1e Hulp",
    "johnny": "Johnny",
    "coffeeshop crush": "Crush",
    "the old church 2": "Old Church 2",
    "family first": "Family First",
    "et-group bv / easy times ii": "Easy Times 2",
    "the other side": "The Otherside",
    "free i": "Free I",
    "the saint": "The Saint",
    "andalucia": "The Balboa Family",
    "balou amsterdam bv": "Balou",
    "the bushdocter": "The Bushdocter",
    "smokey's": "Smokey",
    "new times 2": "New Times 2",
    "coffeeshop the dolphins": "The Dolphins",
    "happy feelings": "Happy Feelings",
    "easy times b.v.": "Easy Times",
    "coffeeshop superskunk": "Superskunk 2",
    "hashtag amsterdam": "Hashtag",
    "the bulldog": "The Bulldog Palace",
    "coffeeshop get down": "Get Down To It",
    "coffeeshop the rookies": "The Rookies",
    "terps army": "Terps Army",
    "boerejongens": "Boerejongens Centre",
    "hunters v b.v.": "Hunter's Downtown",
    "utopia exploitatie b.v.": "The Plug Utopia",
    "resin": "Resin",
    "420cafe": "420 Cafe",
    "coffeeshop de kroon twee": "Tha Dogg House 2",
    "babylon": "Babylon",
    "barraka": "Barraka",
    "abraxas": "Abraxas",
    "kadinsky": "Kadinsky",
    "new times": "New Times",
    "the hit b.v.": "The Hit",
    "voyagers": "Voyagers",
    "het gelderse": "Het Gelderse",
    "reefer": "Reefer",
    "city hall": "City Hall",
    "bagheera": "Bagheera",
    "coffeeshop popeye": "Popeye",
    "the corner": "The Corner",
    "coffeeshop hugo de groot": "The Plug West",
    "coffeeshop de supermarkt": "De Supermarkt",
    "coffeeshop sensemillia": "Sensemillia",
    "millennium": "Millennium",
    "blue lagoon": "Blue Lagoon",
    "coffeeshop vondel": "Vondel",
    "coffeeshop marley's b.v.": "Risky Business",
    "coffeeshop loft": "Loft",
    "ncc power flower amsterdam": "NCC Power Flower",
    "hunters coffeeshop": "Hunter's West",
    "ruthless": "Ruthless",
    "sinbad": "New Amsterdam",
    "coffeeshop massawa / west": "Massawa",
    "coffeeshop flash back": "Flashback",
    "carmelo b.v.": "Aktama 2",
    "coffeeshop west": "Coffeeshop West",
    "coffeeshop the dream": "The Dream",
    "coffeeshop el marssa": "El Marssa",
    "afs  b.v.": "Boerejongens West",
    "afs b.v.": "Boerejongens West",
    "koffiehuis de prijs": "De Prijs",
    "coffeeshop bullwackie": "Bullwackie",
    "pardas b.v.": "Bij",
    "coffeeshop pacific": "Pacific",
    "stones coffeeshop": "Stones",
    "coffeeshop-galerie \"katsu\"": "Katsu",
    "coffeeshop papillon": "Papillon",
    "coffeeshop media bv": "Club Media",
    "program coffeeshop": "ProGram",
    "coffeeshop nice place": "Nice Place",
    "blue sea b.v.": "Blue Sea",
    "coffeeshop warda 1": "Warda 1",
    "superfly amsterdam b.v.": "SuperFly",
    "coffeeshop ibiza": "Ibiza",
    "coffeeshop d & l": "D and L",
    "coffeeshop carmona": "Carmona",
    "galerie/coffeeshop yoyo": "Yo-Yo",
    "best friends oud zuid bv": "Best Friends Oud-Zuid",
    "de kade b.v.": "De Kade",
    "trimat bv coffeeshop dna": "DNA",
    "coffeeshop relax": "Relax Zuid",
    "coffeeshop topweazle": "Smokerdam",
    "koffieshop happy days": "Happy Days",
    "de ballon": "Het Ballonnetje",
    "nogal wiedes": "Nogal Wiedes",
    "catch 33": "Catch 33",
    "coffeeshop chapiteau": "Chapiteau",
    "coffeeshop de republiek": "de Republiek",
}

SKIP_NAME_RE = re.compile(
    r"(seed|growshop|grow shop|grow supplies|growsupplies|headshop|smartshop|"
    r"smart shop|smartzone|house of smart|souvenir|museum|college|gallery|"
    r"brandstore|brandshop|info centre|hotel|hemp museum|sensi seed|"
    r"royal queen|paradise seeds|\baura\b|vapestore|e-smok|esmok|"
    r"when nature calls|old indian|sound garden|urban garden|"
    r"h-shop|hash marihuana|cannabis seeds|hempstory|tobacco and raw|"
    r"tobacco king|susies saloon|magic mushroom|innerspace$|"
    r"homegrown fantaseeds|dna genetics|blue moon|alien visitors|"
    r"buddha 3|haarlemmer buddha|buddha winkel|royal seed|hempshopper|"
    r"number one|high end|q and q|laut's|bunyip|mario staalstraat|canna 420|"
    r"sagarmatha|roor shop|smoke shop|smoking bull|chai shop|"
    r"dutch flowers|miss b|azarius|soma mission|head shop)",
    re.I,
)
BAR_ONLY_RE = re.compile(
    r"(\bcafe\b|\bbar\b|nightclub|night bar|vodka bar|brasserie|"
    r"breakfast bar|coffee en broodjes|gottahaves|\bmack\b|"
    r"uptown|hill street blues|excalibur|drink 'n sink|route 66|"
    r"flying dutchman|old church$|black dog|rick's cafe)",
    re.I,
)
KEEP_DESPITE_BAR = {
    "rick's coffeeshop",
    "la tertulia",
    "the bulldog lounge",
    "smokey",
    "smokey's",
    "smokerdam",
    "420 cafe",
    "420cafe",
}

STREET_ALIASES = {
    "sint antoniesbreestraat": "sint antoniesbreestraat",
    "st antoniesbreestraat": "sint antoniesbreestraat",
    "st. antoniesbreestraat": "sint antoniesbreestraat",
    "1e bloemdwarsstraat": "eerste bloemdwarsstraat",
    "eerste bloemdwarsstraat": "eerste bloemdwarsstraat",
    "1e van der helststraat": "eerste van der helststraat",
    "1e van de helststraat": "eerste van der helststraat",
    "eerste van der helststraat": "eerste van der helststraat",
    "2e jan van der heijdenstraat": "tweede jan van der heijdenstraat",
    "2e jan v der heijdenstraat": "tweede jan van der heijdenstraat",
    "tweede jan van der heijdenstraat": "tweede jan van der heijdenstraat",
    "2e laurierdwarsstraat": "tweede laurierdwarsstraat",
    "tweede laurierdwarsstraat": "tweede laurierdwarsstraat",
    "2e nassaustraat": "tweede nassaustraat",
    "tweede nassaustraat": "tweede nassaustraat",
    "1e oosterparkstraat": "eerste oosterparkstraat",
    "eerste oosterparkstraat": "eerste oosterparkstraat",
    "3e oosterparkstraat": "derde oosterparkstraat",
    "derde oosterparkstraat": "derde oosterparkstraat",
    "nieuwezijds voorburgwal": "nieuwezijds voorburgwal",
    "nieuwezijds vorburgwal": "nieuwezijds voorburgwal",
    "van der helstplein": "van der helstplein",
    "daniel stalpertstraat": "daniel stalpertstraat",
    "chassestraat": "chassestraat",
    "chasséstraat": "chassestraat",
    "tt vasumweg": "tt vasumweg",
    "tt. vasumweg": "tt vasumweg",
    "admiralaal de ruijterweg": "admiraal de ruijterweg",
    "admiraal de ruijterweg": "admiraal de ruijterweg",
    "oude schans": "oudeschans",
    "oudeschans": "oudeschans",
    "churchilllaan": "churchilllaan",
    "churchill-laan": "churchilllaan",
    "churchill laan": "churchilllaan",
    "st pieterspoortsteeg": "sint pieterspoortsteeg",
    "sint pieterspoortsteeg": "sint pieterspoortsteeg",
    "st. pieterspoortsteeg": "sint pieterspoortsteeg",
}


def xz(lat: float, lon: float) -> tuple[float, float]:
    mlat = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
    mlon = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))
    return (lon - LON0) * mlon, -(lat - LAT0) * mlat


def rd_to_wgs(x: float, y: float) -> tuple[float, float]:
    dX = (x - 155000.0) * 1e-5
    dY = (y - 463000.0) * 1e-5
    lat = 52.15517440 + (
        3235.65389 * dY
        - 32.58297 * dX * dX
        - 0.24750 * dY * dY
        - 0.84978 * dX * dX * dY
        - 0.06550 * dY * dY * dY
        - 0.01709 * dX * dX * dY * dY
        - 0.00738 * dX
        + 0.00530 * dX**4
        - 0.00039 * dX * dX * dY**3
        + 0.00033 * dX**4 * dY
        - 0.00012 * dX * dY
    ) / 3600
    lon = 5.38720621 + (
        5260.52916 * dX
        + 105.94684 * dX * dY
        + 2.45656 * dX * dY * dY
        - 0.81885 * dX**3
        + 0.05594 * dX * dY**3
        - 0.05607 * dX**3 * dY
        + 0.01199 * dY
        - 0.00256 * dX**3 * dY * dY
        + 0.00128 * dX * dY**4
        + 0.00022 * dY * dY
        - 0.00022 * dX * dX
        + 0.00026 * dX**5
    ) / 3600
    return lat, lon


def fetch(url: str, data: bytes | None = None, timeout: int = 70) -> bytes:
    req = urllib.request.Request(url, data=data, headers={"User-Agent": UA, "Accept": "application/json"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def fold(s: str) -> str:
    s = unicodedata.normalize("NFKD", s or "")
    s = "".join(ch for ch in s if not unicodedata.combining(ch))
    return s.lower().strip()


def slugify(s: str) -> str:
    s = fold(s)
    s = re.sub(r"[^a-z0-9]+", "-", s).strip("-")
    return s or "shop"


def normalize_street(street: str) -> str:
    s = fold(street)
    s = s.replace("ß", "ss")
    s = re.sub(r"[.'’]", "", s)
    s = re.sub(r"\s+", " ", s).strip()
    return STREET_ALIASES.get(s, s)


def parse_address(text: str) -> tuple[str, str, str] | None:
    if not text:
        return None
    t = text.replace("Amsterdam", " ").replace(",", " ")
    t = re.sub(r"\b\d{4}\s*[A-Z]{2}\b", " ", t, flags=re.I)
    t = re.sub(r"\s+", " ", t).strip()
    # Keep the first house number of a range such as 83-85 or 12-14.
    m = re.match(
        r"^(.+?)\s+(\d+)(?:\s*[-/]\s*\d+)?\s*[-/]?\s*([A-Za-z][A-Za-z0-9]*)?",
        t,
    )
    if not m:
        return None
    street = normalize_street(m.group(1))
    number = m.group(2)
    suffix = (m.group(3) or "").upper()
    return street, number, suffix


def addr_key(street: str, number: str) -> str:
    return f"{normalize_street(street)}|{number}"


def in_coverage(lat: float | None, lon: float | None, postcode: str | None) -> bool:
    pc = (postcode or "").replace(" ", "")
    if pc[:3] in SKIP_POSTCODE_PREFIX or pc[:4] in SKIP_POSTCODE_PREFIX:
        return False
    if lat is None or lon is None:
        return True
    return COVER_LAT0 <= lat <= COVER_LAT1 and COVER_LON0 <= lon <= COVER_LON1


def district_for(street: str, postcode: str, lat: float | None, lon: float | None) -> str:
    st = normalize_street(street)
    pc = (postcode or "").replace(" ", "").upper()
    pc4 = pc[:4]
    jordaan_streets = {
        "westerstraat", "marnixstraat", "eilandsgracht", "elandsgracht",
        "rozengracht", "eerste bloemdwarsstraat", "tweede laurierdwarsstraat",
        "hazenstraat", "bloemgracht", "goudsbloemstraat", "lindegracht",
        "eerste laurierdwarsstraat", "tweede boomdwarsstraat",
        "brouwersgracht",
    }
    gracht_streets = {
        "herengracht", "keizersgracht", "prinsengracht", "singel",
        "oude leliestraat", "huidenstraat", "berenstraat", "runstraat",
        "raadhuisstraat", "leidsegracht", "reguliersgracht", "vijzelgracht",
        "vijzelstraat", "utrechtsestraat", "kerkstraat", "leidsestraat",
        "zieseniskade", "weteringschans",
    }
    binnenstad_haarlemmer = {
        "haarlemmerstraat", "haarlemmerdijk", "binnen oranjestraat", "singel",
        "brouwersgracht",
    }
    if pc4 in {"1011", "1012"}:
        return "Binnenstad"
    if pc4 == "1013":
        if st in {"knollendamstraat", "spaarndammerdijk", "spaarndammerstraat", "barentszstraat", "zaanstraat"}:
            return "Spaarndammerbuurt-Westerdok"
        return "Binnenstad"
    if pc4 == "1015":
        if st in {"westerstraat", "marnixstraat"}:
            return "Jordaan"
        if st == "brouwersgracht":
            # 137 sits on the Jordaan side; 11 is Grachtengordel-West.
            return "Jordaan" if pc.startswith("1015GE") else "Grachtengordel"
        if st in gracht_streets:
            return "Grachtengordel"
        if st in jordaan_streets:
            return "Jordaan"
        return "Grachtengordel"
    if pc4 == "1016":
        if st in {"huidenstraat", "berenstraat", "runstraat", "raadhuisstraat"}:
            return "Grachtengordel"
        return "Jordaan"
    if pc4 == "1017":
        return "Grachtengordel"
    if pc4 == "1018":
        if st in {"roetersstraat", "sarphatistraat"}:
            return "Weesperbuurt-Plantage"
        return "Oostelijke Eilanden"
    if pc4 in {"1051", "1052"}:
        return "Staatsliedenbuurt"
    if pc4 in {"1053", "1054"}:
        return "Oud-West"
    if pc4 == "1055":
        return "Bos en Lommer"
    if pc4 in {"1056", "1057", "1058"}:
        if st in {"baarsjesweg", "bonairestraat", "admiraal de ruijterweg", "jan van galenstraat", "orteliusstraat"}:
            return "De Baarsjes"
        if st in {"surinamestraat", "woestduinstraat"}:
            return "Hoofddorppleinbuurt"
        return "Oud-West"
    if pc4 == "1071":
        return "Museumkwartier"
    if pc4 in {"1072", "1073", "1074"}:
        return "De Pijp"
    if pc4 == "1075":
        return "Willemspark"
    if pc4 == "1076":
        return "Stadionbuurt"
    if pc4 in {"1078", "1079"}:
        return "Rivierenbuurt"
    if pc4 in {"1091", "1092"}:
        return "Oosterparkbuurt"
    if pc4 == "1093":
        return "Dapperbuurt"
    if st in jordaan_streets:
        return "Jordaan"
    if st in gracht_streets:
        return "Grachtengordel"
    if st in {
        "oudezijds voorburgwal", "oudezijds achterburgwal", "warmoesstraat",
        "nieuwendijk", "damrak", "damstraat", "nieuwmarkt", "kloveniersburgwal",
        "geldersekade", "zeedijk", "sint antoniesbreestraat", "oude hoogstraat",
        "oude schans", "oudeschans", "martelaarsgracht", "prins hendrikkade", "droogbak",
        "haarlemmerstraat", "haarlemmerdijk", "nieuwezijds voorburgwal",
        "spuistraat", "kalverstraat", "nes", "rode loper",
    }:
        return "Binnenstad"
    if lat is not None and lon is not None:
        if lon < 4.878 and lat > 52.368:
            return "Jordaan"
        if lat < 52.360 and lon > 4.888:
            return "De Pijp"
        if 4.878 <= lon <= 4.905 and 52.360 <= lat <= 52.375:
            return "Grachtengordel"
        if lon > 4.890 and lat > 52.367:
            return "Binnenstad"
    return "Unknown"


def expand_ordinal_street(street: str) -> str:
    st = normalize_street(street)
    repl = (
        ("1e ", "eerste "),
        ("2e ", "tweede "),
        ("3e ", "derde "),
        ("1ste ", "eerste "),
        ("2de ", "tweede "),
    )
    for a, b in repl:
        if st.startswith(a):
            st = b + st[len(a):]
            break
    return st


def pretty_street(street: str) -> str:
    special = {
        "sint antoniesbreestraat": "Sint Antoniesbreestraat",
        "sint pieterspoortsteeg": "Sint Pieterspoortsteeg",
        "oudeschans": "Oudeschans",
        "churchilllaan": "Churchill-laan",
        "eerste bloemdwarsstraat": "Eerste Bloemdwarsstraat",
        "eerste van der helststraat": "Eerste van der Helststraat",
        "tweede jan van der heijdenstraat": "Tweede Jan van der Heijdenstraat",
        "tweede laurierdwarsstraat": "Tweede Laurierdwarsstraat",
        "tweede nassaustraat": "Tweede Nassaustraat",
        "eerste oosterparkstraat": "Eerste Oosterparkstraat",
        "derde oosterparkstraat": "Derde Oosterparkstraat",
        "daniel stalpertstraat": "Daniël Stalpertstraat",
        "chassestraat": "Chasséstraat",
        "nieuwezijds voorburgwal": "Nieuwezijds Voorburgwal",
        "oudezijds voorburgwal": "Oudezijds Voorburgwal",
        "oudezijds achterburgwal": "Oudezijds Achterburgwal",
        "admiraal de ruijterweg": "Admiraal de Ruijterweg",
        "jan pieter heijestraat": "Jan Pieter Heijestraat",
        "gillis van ledenberchstraat": "Gillis van Ledenberchstraat",
        "frederik hendrikstraat": "Frederik Hendrikstraat",
        "balthasar floriszstraat": "Balthasar Floriszstraat",
        "korte leidsedwarsstraat": "Korte Leidsedwarsstraat",
        "korte koningsstraat": "Korte Koningsstraat",
        "nieuwe herengracht": "Nieuwe Herengracht",
        "nieuwe nieuwstraat": "Nieuwe Nieuwstraat",
        "oude leliestraat": "Oude Leliestraat",
        "prins hendrikkade": "Prins Hendrikkade",
        "van der helstplein": "Van der Helstplein",
        "van ostadestraat": "Van Ostadestraat",
        "van woustraat": "Van Woustraat",
        "van hogendorpstraat": "Van Hogendorpstraat",
        "van boetzelaerstraat": "Van Boetzelaerstraat",
        "witte de withstraat": "Witte de Withstraat",
        "pieter vlamingstraat": "Pieter Vlamingstraat",
        "binnen oranjestraat": "Binnen Oranjestraat",
        "bos en lommerweg": "Bos en Lommerweg",
        "jan van galenstraat": "Jan van Galenstraat",
        "jan hanzenstraat": "Jan Hanzenstraat",
        "de clercqstraat": "De Clercqstraat",
        "korte kolksteeg": "Korte Kolksteeg",
        "jonge roelensteeg": "Jonge Roelensteeg",
        "haringpakkerssteeg": "Haringpakkerssteeg",
        "langebrugsteeg": "Langebrugsteeg",
        "rosmarijnsteeg": "Rosmarijnsteeg",
    }
    st = expand_ordinal_street(street)
    if st in special:
        return special[st]
    words = []
    for p in st.split():
        if p in {"de", "van", "der", "het"}:
            words.append(p)
        elif p in {"eerste", "tweede", "derde"}:
            words.append(p.capitalize())
        else:
            words.append(p.capitalize())
    return " ".join(words)


def format_address(street: str, number: str, suffix: str, postcode: str) -> str:
    suf = f"-{suffix}" if suffix else ""
    pc = f", {postcode}" if postcode else ""
    return f"{pretty_street(street)} {number}{suf}{pc} Amsterdam"


def trading_name(raw: str, street: str, number: str) -> str:
    key = fold(raw)
    st = normalize_street(street)
    if st == "oudezijds voorburgwal" and number == "220":
        return "The Bulldog Energy"
    if st == "oudezijds voorburgwal" and number in {"88", "90"}:
        return "The Bulldog No. 90"
    if st == "singel" and number == "12":
        return "The Bulldog Rockshop"
    if st == "oudezijds voorburgwal" and number == "132":
        return "The Plug Utopia"
    mapped = TRADING_NAMES.get(key)
    if mapped:
        return mapped
    name = re.sub(r"\s+", " ", raw or "").strip()
    name = re.sub(r"^(coffeeshop|coffee shop)\s+", "", name, flags=re.I)
    return name or raw


def is_non_coffeeshop_name(name: str) -> bool:
    n = name or ""
    if fold(n) in KEEP_DESPITE_BAR:
        return False
    if SKIP_NAME_RE.search(n):
        return True
    if BAR_ONLY_RE.search(n) and "coffeeshop" not in fold(n):
        return True
    return False


def parse_acd_open(text: str) -> list[dict]:
    rows = []
    in_table = False
    for line in text.splitlines():
        if line.startswith("| Shop Name"):
            in_table = True
            continue
        if in_table and line.startswith("| ---"):
            continue
        if in_table and line.startswith("|"):
            parts = [p.strip() for p in line.strip("|").split("|")]
            if len(parts) < 2:
                continue
            name, address = parts[0], parts[1]
            if name in {"Amsterdam Genetics Bar", "Cafe Bar Amsterdam"} or address == "":
                break
            if name == "Barney's Uptown":
                break
            rows.append({"name": name, "address": address, "source": "coffeeshopdirect.com open list"})
        elif in_table and not line.startswith("|"):
            if rows:
                break
    return rows


def parse_acd_history(text: str) -> list[dict]:
    rows = []
    in_ams = False
    for line in text.splitlines():
        if line.startswith("| Amsterdam |"):
            in_ams = True
            continue
        if in_ams and re.match(r"^\| [A-Z][a-z].* \| \| \| \| \| \| \|$", line) and "Amsterdam" not in line:
            # next city header like | Apeldoorn | ...
            if not line.startswith("| Amsterdam"):
                # city headers have empty remaining cells
                cells = [c.strip() for c in line.strip("|").split("|")]
                if cells and cells[0] and all(not c for c in cells[1:]):
                    break
        if not in_ams or not line.startswith("|"):
            continue
        cells = [c.strip() for c in line.strip("|").split("|")]
        if len(cells) < 2:
            continue
        address = cells[0]
        if not address or address == "Amsterdam":
            continue
        history = [c for c in cells[1:] if c]
        rows.append({"address": address, "cells": history})
        if address.startswith("Apeldoorn") or address == "Apeldoorn":
            break
    return rows


def history_closed_names(cells: list[str]) -> list[tuple[str, str]]:
    out = []
    for cell in cells:
        if "(closed" not in cell.lower() and "closed" not in cell.lower():
            continue
        name = re.split(r"\s*\(closed", cell, flags=re.I)[0].strip()
        name = re.sub(r"\s+", " ", name)
        if not name or is_non_coffeeshop_name(name):
            continue
        if re.search(r"\b(grow|supplies|chai|souvenir|smart)\b", name, re.I):
            continue
        out.append((name, cell))
    return out


class _AcdTableParser(HTMLParser):
    def __init__(self) -> None:
        super().__init__()
        self.rows: list[list[tuple[str, list[str]]]] = []
        self._in_tr = False
        self._in_td = False
        self._cells: list[tuple[str, list[str]]] = []
        self._text: list[str] = []
        self._alts: list[str] = []

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        ad = dict(attrs)
        if tag == "tr":
            self._in_tr = True
            self._cells = []
        elif tag == "td" and self._in_tr:
            self._in_td = True
            self._text = []
            self._alts = []
        elif tag == "img" and self._in_td:
            alt = ad.get("alt") or ad.get("title") or ""
            if alt:
                self._alts.append(alt)
        elif tag == "br" and self._in_td:
            self._text.append(" ")

    def handle_endtag(self, tag: str) -> None:
        if tag == "td" and self._in_td:
            text = " ".join("".join(self._text).split())
            self._cells.append((text, list(self._alts)))
            self._in_td = False
        elif tag == "tr" and self._in_tr:
            if self._cells:
                self.rows.append(self._cells)
            self._in_tr = False

    def handle_data(self, data: str) -> None:
        if self._in_td:
            self._text.append(data)


def parse_acd_type_html(html: str) -> dict[str, list[dict]]:
    parser = _AcdTableParser()
    parser.feed(html)
    open_rows = []
    closed_rows = []
    other_rows = []
    for cells in parser.rows:
        if len(cells) < 2:
            continue
        name, alts = cells[0]
        address = cells[1][0]
        kind = alts[0] if alts else ""
        if not name or not address:
            continue
        rec = {"name": name, "address": address, "kind": kind, "source": "coffeeshopdirect.com type list"}
        if kind == "Cannabis Coffeeshop":
            open_rows.append(rec)
        elif kind == "Closed Coffeeshop":
            closed_rows.append(rec)
        elif kind:
            other_rows.append(rec)
    return {"open": open_rows, "closed": closed_rows, "other": other_rows}


def parse_acd_history_html(html: str) -> list[dict]:
    parser = _AcdTableParser()
    parser.feed(html)
    rows = []
    in_ams = False
    for cells in parser.rows:
        if not cells:
            continue
        address = cells[0][0]
        if address == "Amsterdam" and all(not c[0] for c in cells[1:]):
            in_ams = True
            continue
        if in_ams and address and all(not c[0] for c in cells[1:]) and address != "Amsterdam":
            # Next city header.
            break
        if not in_ams or not address or address == "Amsterdam":
            continue
        entries = []
        texts = []
        for text, alts in cells[1:]:
            if not text:
                continue
            kind = alts[0] if alts else ""
            name = text
            name = re.sub(r"\s*\(closed[^)]*\)\s*", " ", name, flags=re.I)
            name = re.split(r"\s+(Up to|From|Until|Around|Before|Pre-2000|Rebrand)", name)[0].strip()
            name = re.sub(r"\s+(Pre-2000|\d{4}s)$", "", name).strip()
            name = re.sub(
                r"\s+((Early|Closed early)\s+)?(\d{4}s|\d{4})(\s+to\s+(around\s+)?(\d{4}|early\s+\d{4}|\d{4}s))?.*$",
                "",
                name,
                flags=re.I,
            ).strip()
            name = re.sub(r"\s+Pink Floyd reference$", "", name, flags=re.I).strip()
            name = re.sub(r"\s+Early$", "", name, flags=re.I).strip()
            closed = "(closed" in text.lower() or "closed" in text.lower()
            entries.append({"name": name, "kind": kind, "closed": closed, "text": text})
            texts.append(text)
        rows.append({"address": address, "cells": texts, "entries": entries})
    return rows


def history_present_name(cells: list[str]) -> str | None:
    if not cells:
        return None
    last = cells[-1]
    if "(closed" in last.lower():
        return None
    name = re.split(r"\s+(Up to|From|Until|Around|Before|Pre-2000|Rebrand)", last)[0].strip()
    return name or last


def osm_is_coffeeshop(tags: dict) -> bool:
    name = tags.get("name") or ""
    shop = tags.get("shop")
    amenity = tags.get("amenity")
    cuisine = fold(tags.get("cuisine") or "")
    if shop == "cannabis":
        # Seed shops and head shops sometimes inherit shop=cannabis.
        if is_non_coffeeshop_name(name) or "seed" in fold(name) or fold(name) in {"head shop", "azarius"}:
            return False
        if "miss b" in fold(name):
            return False
        return True
    if amenity == "cannabis":
        return True
    if "soft_drugs" in cuisine or "cannabis" in cuisine:
        return True
    # "Coffee Shop" in a cafe name is not enough: Dutch coffee cafes use that
    # English spelling. Require a cannabis tag as well.
    if amenity in {"cafe", "pub"} and re.search(r"coffeeshop", name, re.I):
        return True
    return False


def load_or_fetch_sources() -> dict:
    os.makedirs(CACHE_DIR, exist_ok=True)
    cache: dict = {}
    if os.path.exists(SRC_CACHE):
        cache = json.load(open(SRC_CACHE))

    if "osm" not in cache:
        raw = fetch("https://overpass-api.de/api/interpreter", OVERPASS_QUERY.encode())
        cache["osm"] = json.loads(raw.decode())
    if "horeca" not in cache:
        url = (
            "https://api.data.amsterdam.nl/v1/horeca/exploitatievergunning/"
            "?zaakSpecificatie=coffeeshop&_format=json&_pageSize=200"
        )
        cache["horeca"] = json.loads(fetch(url).decode())
    cache["gedooglijst"] = [
        {"street": s, "number": n, "suffix": suf, "postcode": pc} for s, n, suf, pc in GEDOOGLIJST
    ]
    cache["gedooglijst_source"] = (
        "https://lokaleregelgeving.overheid.nl/CVDR756282/1"
    )
    # Directory pages. Prefer a local HTML snapshot, otherwise fetch.
    # Type icons separate coffeeshops from bars, smartshops, headshops, growshops.
    open_html_path = os.path.join("/tmp/gtams_shops", "acd_open.html")
    hist_html_path = os.path.join("/tmp/gtams_shops", "acd_history.html")
    open_html = None
    hist_html = None
    if os.path.exists(open_html_path):
        open_html = open(open_html_path, encoding="utf-8", errors="replace").read()
    elif "acd_closed" not in cache:
        open_html = fetch("https://www.coffeeshopdirect.com/atx-amsterdam.html").decode("utf-8", "replace")
    if os.path.exists(hist_html_path):
        hist_html = open(hist_html_path, encoding="utf-8", errors="replace").read()
    elif "acd_history" not in cache or not (cache.get("acd_history") or [{}])[0].get("entries"):
        hist_html = fetch("https://www.coffeeshopdirect.com/set-history-chart.html").decode("utf-8", "replace")
    if open_html:
        typed = parse_acd_type_html(open_html)
        cache["acd_open"] = [
            {"name": r["name"], "address": r["address"], "source": "coffeeshopdirect.com open list"}
            for r in typed["open"]
        ]
        cache["acd_closed"] = typed["closed"]
        cache["acd_other"] = typed["other"]
        cache["acd_open_source"] = "https://www.coffeeshopdirect.com/atx-amsterdam.html"
        cache["acd_closed_source"] = "https://www.coffeeshopdirect.com/atx-amsterdam.html"
    if hist_html:
        cache["acd_history"] = parse_acd_history_html(hist_html)
        cache["acd_history_source"] = "https://www.coffeeshopdirect.com/set-history-chart.html"
    cache.setdefault("pdok", {})
    cache["projection"] = {"lat0": LAT0, "lon0": LON0}
    cache["fetched_note"] = "OSM Overpass, Amsterdam horeca API, gedooglijst, ACD, PDOK"
    with open(SRC_CACHE, "w") as f:
        json.dump(cache, f, indent=2, ensure_ascii=False)
    return cache


def query_street(query: str) -> str:
    q = re.sub(r"\s+Amsterdam\s*$", "", query, flags=re.I).strip()
    q = re.sub(r"\s+\d+\S*$", "", q).strip()
    return normalize_street(q)


def streets_match(want: str, got: str, label: str = "") -> bool:
    def compact(s: str) -> str:
        return re.sub(r"[^a-z0-9]", "", normalize_street(s))
    a, b = compact(want), compact(got)
    if a and b and (a == b or a in b or b in a):
        return True
    return bool(a) and a in compact(label)


def pdok_hit_in_amsterdam(hit: dict | None, want: str | None, query: str = "") -> bool:
    if not hit:
        return False
    if want and str(hit.get("huisnummer") or "") != str(want):
        return False
    label = hit.get("weergavenaam") or ""
    plaats = hit.get("woonplaatsnaam") or ""
    if plaats and fold(plaats) != "amsterdam":
        return False
    if "amsterdam" not in fold(label) and not hit.get("approx"):
        return False
    if query and not streets_match(query_street(query), hit.get("straatnaam") or "", label):
        return False
    pc = (hit.get("postcode") or "").replace(" ", "")
    if pc and not pc.startswith("10"):
        return False
    lat, lon = hit.get("lat"), hit.get("lon")
    if lat is None or lon is None:
        return False
    # Greater Amsterdam box; tighter coverage is applied later.
    return 52.28 <= float(lat) <= 52.43 and 4.73 <= float(lon) <= 5.08


def pdok_lookup(cache: dict, query: str) -> dict | None:
    pdok = cache.setdefault("pdok", {})
    cached = pdok.get(query)
    want = None
    mnum = re.search(r"(\d+)", query)
    if mnum:
        want = mnum.group(1)
    if cached is None and query in pdok:
        # Retry earlier failed or mismatched lookups.
        cached = None
    elif pdok_hit_in_amsterdam(cached, want, query):
        if not cached.get("postcode") and cached.get("weergavenaam"):
            pm = re.search(r"\b(\d{4}\s?[A-Z]{2})\b", cached["weergavenaam"])
            if pm:
                cached["postcode"] = pm.group(1).replace(" ", "")
        return cached
    params = {
        "q": query,
        "rows": 40,
        "fq": ["type:adres", "woonplaatsnaam:Amsterdam"],
    }
    if want:
        params["fq"].append(f"huisnummer:{want}")
    # doseq for repeated fq
    q = urllib.parse.urlencode(params, doseq=True)
    url = "https://api.pdok.nl/bzk/locatieserver/search/v3_1/free?" + q
    try:
        data = json.loads(fetch(url, timeout=25).decode())
    except Exception as exc:
        pdok[query] = None
        print("PDOK fail", query, exc)
        return None
    docs = data.get("response", {}).get("docs") or []
    doc = None
    for cand in docs:
        if want and str(cand.get("huisnummer") or "") != want:
            continue
        plaats = (cand.get("woonplaatsnaam") or "")
        if plaats and fold(plaats) != "amsterdam":
            continue
        label = cand.get("weergavenaam") or ""
        if "amsterdam" not in fold(label):
            continue
        if not streets_match(query_street(query), cand.get("straatnaam") or "", label):
            continue
        doc = cand
        break
    if doc is None:
        pdok[query] = None
        return None
    ll = doc.get("centroide_ll") or ""
    m = re.search(r"POINT\(([-\d.]+) ([-\d.]+)\)", ll)
    if not m:
        pdok[query] = None
        return None
    lon, lat = float(m.group(1)), float(m.group(2))
    postcode = doc.get("postcode")
    if not postcode and doc.get("weergavenaam"):
        pm = re.search(r"\b(\d{4}\s?[A-Z]{2})\b", doc.get("weergavenaam"))
        if pm:
            postcode = pm.group(1).replace(" ", "")
    rec = {
        "lat": lat,
        "lon": lon,
        "weergavenaam": doc.get("weergavenaam"),
        "postcode": postcode,
        "straatnaam": doc.get("straatnaam"),
        "huisnummer": doc.get("huisnummer"),
    }
    pdok[query] = rec
    time.sleep(0.08)
    return rec


def pdok_geocode_address(cache: dict, street: str, number: str) -> tuple[dict | None, str]:
    """Return a PDOK hit and a placement note. Interpolate only from same-street neighbours."""
    query = f"{pretty_street(street)} {number} Amsterdam"
    hit = pdok_lookup(cache, query)
    if hit:
        return hit, f"Geocoded as {hit.get('weergavenaam')}"
    try:
        target = int(number)
    except ValueError:
        return None, ""
    neighbours: list[tuple[int, dict]] = []
    for delta in (1, -1, 2, -2, 3, -3, 4, -4, 6, -6, 8, -8):
        nn = target + delta
        if nn <= 0:
            continue
        nhit = pdok_lookup(cache, f"{pretty_street(street)} {nn} Amsterdam")
        if nhit:
            neighbours.append((nn, nhit))
        lows = [n for n, _ in neighbours if n < target]
        highs = [n for n, _ in neighbours if n > target]
        if lows and highs:
            break
    if not neighbours:
        return None, ""
    lows = [(n, h) for n, h in neighbours if n < target]
    highs = [(n, h) for n, h in neighbours if n > target]
    if lows and highs:
        n0, h0 = max(lows, key=lambda x: x[0])
        n1, h1 = min(highs, key=lambda x: x[0])
        span = n1 - n0
        t = 0.0 if span == 0 else (target - n0) / span
        lat = h0["lat"] + (h1["lat"] - h0["lat"]) * t
        lon = h0["lon"] + (h1["lon"] - h0["lon"]) * t
        postcode = h0.get("postcode") or h1.get("postcode")
        note = (
            f"House number {number} is absent from the current BAG extract; "
            f"interpolated on {pretty_street(street)} between {n0} and {n1}."
        )
    else:
        n0, h0 = min(neighbours, key=lambda x: abs(x[0] - target))
        lat, lon = h0["lat"], h0["lon"]
        postcode = h0.get("postcode")
        note = (
            f"House number {number} is absent from the current BAG extract; "
            f"placed at nearest same-street address {pretty_street(street)} {n0}."
        )
    rec = {
        "lat": lat,
        "lon": lon,
        "weergavenaam": f"{pretty_street(street)} {number} Amsterdam (approx)",
        "postcode": postcode,
        "straatnaam": pretty_street(street),
        "huisnummer": number,
        "approx": True,
    }
    cache.setdefault("pdok", {})[query] = rec
    return rec, note


def osm_point(el: dict) -> tuple[float, float] | None:
    if "lat" in el and "lon" in el:
        return float(el["lat"]), float(el["lon"])
    c = el.get("center") or {}
    if "lat" in c and "lon" in c:
        return float(c["lat"]), float(c["lon"])
    return None


def nearest_osm(osm_shops: list[dict], lat: float, lon: float, max_m: float = 45.0) -> dict | None:
    best = None
    best_d = max_m
    for s in osm_shops:
        dlat = (s["lat"] - lat) * 111132.0
        dlon = (s["lon"] - lon) * 111412.0 * math.cos(math.radians(lat))
        d = math.hypot(dlat, dlon)
        if d < best_d:
            best_d = d
            best = s
    return best


def c_escape(s: str) -> str:
    return (s or "").replace("\\", "\\\\").replace('"', '\\"')


def known_facade_notes() -> dict[str, dict]:
    return {
        "the-jolly-joker": {
            "facade_note": "Corner building on Nieuwmarkt, large window onto the square; OSM tags it as a cafe with cuisine=soft_drugs.",
            "colours": "unknown",
            "reference_urls": [
                "https://www.jolly-joker-amsterdam.nl/",
                "https://www.openstreetmap.org/node/4487381615",
            ],
        },
        "green-place": {
            "facade_note": "Kloveniersburgwal front; a 2024 Wikipedia photo caption describes the exterior wall as entirely covered with stickers.",
            "colours": "unknown; sticker-covered front reported",
            "reference_urls": [
                "https://en.wikipedia.org/wiki/Coffeeshop_(Netherlands)",
                "https://www.openstreetmap.org/node/4135965001",
            ],
        },
        "grey-area": {
            "facade_note": "Tiny Oude Leliestraat front; a 2026 visitor guide describes it as sticker-covered.",
            "colours": "unknown; sticker-covered front reported",
            "reference_urls": [
                "https://amsterdam-travel-guide.net/coffeeshops/",
            ],
        },
        "solo": {
            "facade_note": "Korte Koningsstraat front just east of Nieuwmarkt.",
            "colours": "unknown",
            "reference_urls": ["https://www.openstreetmap.org/node/2725748640"],
        },
        "goa": {
            "facade_note": "Kloveniersburgwal front south of Nieuwmarkt.",
            "colours": "unknown",
            "reference_urls": ["https://www.openstreetmap.org/node/2724826982"],
        },
        "tyson-2-0-nieuwmarkt": {
            "facade_note": "Nieuwmarkt 14 front; municipal permit still uses the former name The Greenhouse Effect.",
            "colours": "unknown",
            "reference_urls": ["https://www.coffeeshopdirect.com/atx-amsterdam.html"],
        },
        "rock-it": {
            "facade_note": "Nieuwmarkt front near De Waag.",
            "colours": "unknown",
            "reference_urls": ["https://www.openstreetmap.org/node/251171043"],
        },
        "greenhouse-united": {
            "facade_note": "Haarlemmerstraat front opposite the former West India House; interior Delft-blue mural described by the operator.",
            "colours": "unknown",
            "reference_urls": [
                "https://greenhousecoffeeshops.com/locations/green-house-united-coffeeshop/"
            ],
        },
        "mellow-yellow": {
            "facade_note": "Closed shop on Vijzelgracht; older visitor notes mention a bright yellow exterior light.",
            "colours": "yellow lighting reported in older visitor notes",
            "reference_urls": ["https://www.coffeeshopdirect.com/mellowyellow.html"],
        },
    }


def merge_shops(cache: dict) -> list[dict]:
    shops: dict[str, dict] = {}

    def upsert(key: str, **fields) -> dict:
        rec = shops.get(key)
        if rec is None:
            rec = {
                "id": "",
                "name": "",
                "address": "",
                "street": "",
                "number": "",
                "suffix": "",
                "postcode": "",
                "district": "",
                "lat": None,
                "lon": None,
                "x": None,
                "z": None,
                "osm_id": None,
                "osm_type": None,
                "source": [],
                "status": "unknown",
                "confidence": "medium",
                "notes": [],
                "former_names": [],
            }
            shops[key] = rec
        for k, v in fields.items():
            if v in (None, "", []):
                continue
            if k == "source":
                for item in v if isinstance(v, list) else [v]:
                    if item not in rec["source"]:
                        rec["source"].append(item)
            elif k == "notes":
                for item in v if isinstance(v, list) else [v]:
                    if item not in rec["notes"]:
                        rec["notes"].append(item)
            elif k == "former_names":
                for item in v if isinstance(v, list) else [v]:
                    if item and item not in rec["former_names"]:
                        rec["former_names"].append(item)
            elif k in {"lat", "lon"}:
                if rec[k] is None:
                    rec[k] = v
            elif k == "osm_id":
                if rec["osm_id"] is None:
                    rec["osm_id"] = v
                    rec["osm_type"] = fields.get("osm_type")
            elif k == "confidence":
                rank = {"low": 0, "medium": 1, "high": 2}
                if rank.get(v, 0) > rank.get(rec.get("confidence") or "low", 0):
                    rec[k] = v
            elif k == "acd_coffeeshop":
                rec[k] = True
            elif not rec.get(k):
                rec[k] = v
            elif k == "status" and rec["status"] == "unknown":
                rec[k] = v
            elif k == "name" and (not rec["name"] or rec["name"].endswith("B.V.") or rec["name"].endswith("BV")):
                rec[k] = v
        return rec

    osm_shops = []
    for el in cache.get("osm", {}).get("elements", []):
        tags = el.get("tags") or {}
        if not osm_is_coffeeshop(tags):
            continue
        pt = osm_point(el)
        if not pt:
            continue
        lat, lon = pt
        street = tags.get("addr:street") or ""
        number = tags.get("addr:housenumber") or ""
        parsed = parse_address(f"{street} {number}") if street and number else None
        name = tags.get("name") or "unnamed"
        osm_shops.append(
            {
                "id": el["id"],
                "type": el["type"],
                "name": name,
                "lat": lat,
                "lon": lon,
                "street": parsed[0] if parsed else normalize_street(street),
                "number": parsed[1] if parsed else re.sub(r"\D", "", number.split("-")[0]) if number else "",
                "suffix": parsed[2] if parsed else "",
                "postcode": (tags.get("addr:postcode") or "").replace(" ", ""),
                "tags": tags,
            }
        )

    # 1. Municipal permits with coordinates.
    for row in cache.get("horeca", {}).get("_embedded", {}).get("exploitatievergunning", []):
        parsed = parse_address(row.get("adres") or "")
        if not parsed:
            continue
        street, number, suffix = parsed
        key = addr_key(street, number)
        lat = lon = None
        loc = row.get("locatie") or {}
        coords = loc.get("coordinates")
        if coords:
            lat, lon = rd_to_wgs(float(coords[0]), float(coords[1]))
        postcode = (row.get("postcode") or "").replace(" ", "")
        name = trading_name(row.get("zaaknaam") or "", street, number)
        upsert(
            key,
            name=name,
            street=street,
            number=number,
            suffix=suffix,
            postcode=postcode,
            lat=lat,
            lon=lon,
            status="open",
            confidence="high",
            source=[f"Amsterdam horeca permit {row.get('zaaknummer')}: {row.get('zaaknaam')}"],
            notes=[f"Municipal zaaknaam: {row.get('zaaknaam')}"],
        )

    # 2. Directory open list, including shops missing from the horeca extract.
    for row in cache.get("acd_open", []):
        parsed = parse_address(row["address"])
        if not parsed:
            continue
        street, number, suffix = parsed
        key = addr_key(street, number)
        rec = upsert(
            key,
            name=row["name"],
            street=street,
            number=number,
            suffix=suffix,
            status="open",
            source=[row["source"]],
        )
        rec["acd_coffeeshop"] = True
        if rec["name"] != row["name"] and rec["name"]:
            rec["notes"].append(f"Directory trading name: {row['name']}")
            rec["name"] = row["name"]

    # 3. OSM points, matched by address or proximity.
    for s in osm_shops:
        key = addr_key(s["street"], s["number"]) if s["street"] and s["number"] else None
        rec = shops.get(key) if key else None
        if rec is None and s["lat"] is not None:
            # Match an existing shop within 40 m.
            best_key = None
            best_d = 40.0
            for k, cand in shops.items():
                if cand["lat"] is None:
                    continue
                dlat = (cand["lat"] - s["lat"]) * 111132.0
                dlon = (cand["lon"] - s["lon"]) * 111412.0 * math.cos(math.radians(s["lat"]))
                d = math.hypot(dlat, dlon)
                if d < best_d:
                    best_d = d
                    best_key = k
            rec = shops.get(best_key) if best_key else None
        if rec is None:
            # Only create an OSM-only row for a clearly tagged cannabis shop
            # that other sources have not already placed.
            if (s["tags"].get("shop") != "cannabis" and s["tags"].get("amenity") != "cannabis"
                    and "soft_drugs" not in fold(s["tags"].get("cuisine") or "")):
                continue
            if is_non_coffeeshop_name(s["name"]):
                continue
            if not key:
                key = f"osm|{s['type']}|{s['id']}"
            rec = upsert(
                key,
                name=trading_name(s["name"], s["street"], s["number"]),
                street=s["street"],
                number=s["number"],
                suffix=s["suffix"],
                postcode=s["postcode"],
                lat=s["lat"],
                lon=s["lon"],
                status="unknown",
                confidence="medium",
                notes=["OSM-only cannabis tag; not confirmed on the municipal permit extract."],
            )
        rec["osm_id"] = s["id"]
        rec["osm_type"] = s["type"]
        src = f"OSM {s['type']} {s['id']}"
        if src not in rec["source"]:
            rec["source"].append(src)
        if rec["lat"] is None:
            rec["lat"], rec["lon"] = s["lat"], s["lon"]
        if s["postcode"] and not rec["postcode"]:
            rec["postcode"] = s["postcode"]
        tags = s["tags"]
        if tags.get("amenity") == "cafe" and tags.get("cuisine") == "soft_drugs":
            rec["notes"].append("OSM currently tags this as amenity=cafe with cuisine=soft_drugs.")

    # 4. Gedooglijst addresses still missing a record.
    for g in cache.get("gedooglijst", []):
        street, number = normalize_street(g["street"]), g["number"]
        key = addr_key(street, number)
        pc = g["postcode"].replace(" ", "")
        if pc[:3] in SKIP_POSTCODE_PREFIX:
            continue
        if key not in shops:
            upsert(
                key,
                name="",
                street=street,
                number=number,
                suffix=g.get("suffix") or "",
                postcode=pc,
                status="unknown",
                confidence="medium",
                source=["Gemeente Amsterdam gedooglijst 2026"],
                notes=["On the 2026 gedooglijst; trading name taken from directories or OSM when available."],
            )
        else:
            if "Gemeente Amsterdam gedooglijst 2026" not in shops[key]["source"]:
                shops[key]["source"].append("Gemeente Amsterdam gedooglijst 2026")
            if not shops[key]["postcode"]:
                shops[key]["postcode"] = pc

    # 5. Directory closed-coffeeshop list. Type icons keep bars and smartshops out.
    open_addr = {
        addr_key(rec["street"], rec["number"])
        for rec in shops.values()
        if rec["status"] == "open" and rec["street"] and rec["number"]
    }
    for row in cache.get("acd_closed", []):
        parsed = parse_address(row["address"])
        if not parsed:
            continue
        street, number, suffix = parsed
        key = addr_key(street, number)
        if key in open_addr:
            # Same door is still an open coffeeshop under a later name.
            if key in shops and row["name"] not in shops[key]["former_names"]:
                shops[key]["former_names"].append(row["name"])
            continue
        ckey = f"{key}|closed|{slugify(row['name'])}"
        upsert(
            ckey,
            name=row["name"],
            street=street,
            number=number,
            suffix=suffix,
            status="closed",
            confidence="medium",
            source=["coffeeshopdirect.com closed coffeeshop list"],
            notes=["Amsterdam Coffeeshop Directory type icon: Closed Coffeeshop"],
            acd_coffeeshop=True,
        )

    # 6. History: former names on open shops, earlier coffeeshop identities on vacant doors.
    open_keys = set(shops)
    for row in cache.get("acd_history", []):
        parsed = parse_address(row["address"])
        if not parsed:
            continue
        street, number, suffix = parsed
        key = addr_key(street, number)
        entries = row.get("entries") or []
        if entries:
            present = None
            if entries and not entries[-1].get("closed"):
                present = entries[-1].get("name")
            former = [
                e["name"]
                for e in entries
                if e.get("name") and e.get("name") != present and "coffeeshop" in fold(e.get("kind") or "")
            ]
            closed_entries = [
                e for e in entries
                if e.get("name") and "coffeeshop" in fold(e.get("kind") or "")
            ]
        else:
            present = history_present_name(row["cells"])
            closed = history_closed_names(row["cells"])
            former = []
            for cell in row["cells"]:
                nm = re.split(r"\s+(Up to|From|Until|Around|Before|Pre-2000|\(closed)", cell)[0].strip()
                if nm and nm != present:
                    former.append(nm)
            closed_entries = [{"name": n, "text": cell, "kind": "Cannabis Coffeeshop"} for n, cell in closed]
        live = shops.get(key)
        if live and live.get("status") == "open":
            live["former_names"].extend([n for n in former if n not in live["former_names"]])
            src = "coffeeshopdirect.com shop history"
            if src not in live["source"]:
                live["source"].append(src)
            if present and live["name"] and fold(present) not in fold(live["name"]):
                live["notes"].append(f"Directory present-day name: {present}")
            continue
        # Vacant or closed door: keep coffeeshop identities, not bars or smartshops.
        for entry in closed_entries:
            name = entry["name"]
            ckey = f"{key}|closed|{slugify(name)}"
            if ckey in shops or any(
                fold(rec["name"]) == fold(name) and rec["street"] == street and rec["number"] == number
                for rec in shops.values()
            ):
                continue
            upsert(
                ckey,
                name=name,
                street=street,
                number=number,
                suffix=suffix,
                status="closed",
                confidence="medium",
                source=["coffeeshopdirect.com shop history"],
                notes=[entry.get("text") or name],
                acd_coffeeshop=True,
            )

    # Geocode anything without coordinates, and fill missing postcodes.
    for rec in shops.values():
        if not rec["street"] or not rec["number"]:
            continue
        need_point = rec["lat"] is None
        need_pc = not rec["postcode"]
        if not need_point and not need_pc:
            continue
        hit, note = pdok_geocode_address(cache, rec["street"], rec["number"])
        if hit:
            if need_point:
                rec["lat"], rec["lon"] = hit["lat"], hit["lon"]
                rec["source"].append("PDOK Locatieserver")
                rec["notes"].append(note or f"Geocoded as {hit.get('weergavenaam')}")
                if hit.get("approx"):
                    rec["confidence"] = "low"
                elif rec["confidence"] == "high":
                    rec["confidence"] = "medium"
            if hit.get("postcode"):
                rec["postcode"] = rec["postcode"] or hit["postcode"]
        elif need_point:
            rec["confidence"] = "low"
            rec["notes"].append("Could not geocode this address confidently.")

    # Gedooglijst address 36 is listed as Feels Good in the directory history
    # and is absent from the current open list and horeca extract.
    feels = shops.get(addr_key("oudezijds voorburgwal", "36"))
    if feels and not feels["name"]:
        feels["name"] = "Feels Good"
        feels["status"] = "closed"
        feels["notes"].append(
            "On the 2026 gedooglijst, but the directory records Feels Good as closed and it is absent from the current open list."
        )

    # Merge the Bulldog No. 90 permit pair at Oudezijds Voorburgwal 88/90.
    k88 = addr_key("oudezijds voorburgwal", "88")
    k90 = addr_key("oudezijds voorburgwal", "90")
    if k88 in shops and k90 in shops:
        shops[k90]["notes"].append("Municipal permits also list Oudezijds Voorburgwal 88-H for the same operator.")
        shops[k90]["source"].extend([s for s in shops[k88]["source"] if s not in shops[k90]["source"]])
        del shops[k88]

    # Merge range-address duplicates such as Gerard Doustraat 83-85 vs 85.
    by_name_street: dict[tuple[str, str], list[str]] = defaultdict(list)
    for key, rec in shops.items():
        if rec["status"] == "closed" or not rec["name"] or not rec["street"]:
            continue
        by_name_street[(fold(rec["name"]), rec["street"])].append(key)
    for keys in by_name_street.values():
        if len(keys) < 2:
            continue
        keys_sorted = sorted(keys, key=lambda k: int(shops[k]["number"] or 0))
        keep = keys_sorted[-1]
        for extra in keys_sorted[:-1]:
            if extra not in shops or keep not in shops:
                continue
            a, b = shops[keep], shops[extra]
            try:
                if abs(int(a["number"]) - int(b["number"])) > 2:
                    continue
            except ValueError:
                continue
            a["notes"].append(f"Also listed at {pretty_street(b['street'])} {b['number']}.")
            a["source"].extend([s for s in b["source"] if s not in a["source"]])
            if a["osm_id"] is None and b["osm_id"] is not None:
                a["osm_id"] = b["osm_id"]
                a["osm_type"] = b["osm_type"]
            del shops[extra]

    # Same closed door, spelling variants such as Dreadlock / Dread Rock.
    variant_groups = [
        {"dreadlock", "dread rock"},
    ]
    for group in variant_groups:
        hits = [
            key for key, rec in shops.items()
            if fold(rec["name"]) in group and rec["street"] and rec["number"]
        ]
        by_addr: dict[str, list[str]] = defaultdict(list)
        for key in hits:
            by_addr[addr_key(shops[key]["street"], shops[key]["number"])].append(key)
        for keys in by_addr.values():
            if len(keys) < 2:
                continue
            keep = sorted(keys, key=lambda k: (0 if "rock" in fold(shops[k]["name"]) else 1, k))[0]
            for extra in keys:
                if extra == keep or extra not in shops:
                    continue
                shops[keep]["former_names"].append(shops[extra]["name"])
                shops[keep]["source"].extend([s for s in shops[extra]["source"] if s not in shops[keep]["source"]])
                del shops[extra]

    # Merge spelling variants and suffix duplicates of the same closed door.
    by_door: dict[tuple[str, str, str], list[str]] = defaultdict(list)
    for key, rec in shops.items():
        if not rec["name"] or not rec["street"] or not rec["number"]:
            continue
        by_door[(fold(rec["name"]), rec["street"], rec["number"])].append(key)
    for keys in by_door.values():
        if len(keys) < 2:
            continue
        keys_sorted = sorted(keys, key=lambda k: (0 if shops[k]["status"] == "open" else 1, k))
        keep = keys_sorted[0]
        for extra in keys_sorted[1:]:
            if extra not in shops or keep not in shops:
                continue
            a, b = shops[keep], shops[extra]
            a["source"].extend([s for s in b["source"] if s not in a["source"]])
            a["notes"].extend([n for n in b["notes"] if n not in a["notes"]])
            a["former_names"].extend([n for n in b["former_names"] if n not in a["former_names"]])
            if a["lat"] is None and b["lat"] is not None:
                a["lat"], a["lon"] = b["lat"], b["lon"]
            if not a["postcode"] and b["postcode"]:
                a["postcode"] = b["postcode"]
            if a["osm_id"] is None and b["osm_id"] is not None:
                a["osm_id"] = b["osm_id"]
                a["osm_type"] = b["osm_type"]
            if b.get("acd_coffeeshop"):
                a["acd_coffeeshop"] = True
            del shops[extra]

    # Fill remaining names, project, filter coverage, drop non-coffeeshops.
    out = []
    unplaced = []
    used_ids = set()
    for rec in shops.values():
        if rec["name"] and is_non_coffeeshop_name(rec["name"]) and not rec.get("acd_coffeeshop"):
            continue
        other_names = {
            fold(r["name"])
            for r in cache.get("acd_other", [])
            if r.get("kind") in {
                "Smoker's Bar", "Closed Bar", "Smartshop", "Closed Smartshop",
                "Headshop", "Closed Headshop", "Growshop", "Closed Growshop", "Museum",
            }
        }
        if rec["name"] and fold(rec["name"]) in other_names and not rec.get("acd_coffeeshop"):
            continue
        src = rec["source"] if isinstance(rec["source"], list) else [rec["source"]]
        osm_only = src and all(str(s).startswith("OSM ") or str(s).startswith("PDOK") for s in src)
        if rec["status"] == "unknown" and "OSM-only" in (
            rec["notes"] if isinstance(rec["notes"], str) else "; ".join(rec["notes"])
        ):
            continue
        if osm_only and rec["status"] != "closed":
            # Unconfirmed OSM leftovers stay out unless a permit or directory
            # already created the row.
            continue
        if rec["lat"] is None or rec["lon"] is None:
            rec["confidence"] = "low"
            rec["notes"].append("Left unplaced: no reliable coordinate.")
            unplaced.append(
                {
                    "name": rec["name"],
                    "address": format_address(rec["street"], rec["number"], rec["suffix"], rec["postcode"]),
                    "status": rec["status"],
                    "source": "; ".join(rec["source"]) if isinstance(rec["source"], list) else rec["source"],
                }
            )
            continue
        if not in_coverage(rec["lat"], rec["lon"], rec["postcode"]):
            continue
        if rec["postcode"] and (
            rec["postcode"][:3] in SKIP_POSTCODE_PREFIX or rec["postcode"][:4] in SKIP_POSTCODE_PREFIX
        ):
            continue
        if not rec["name"]:
            rec["name"] = f"Coffeeshop {pretty_street(rec['street'])} {rec['number']}".strip()
            rec["confidence"] = "low"
            rec["notes"].append("No trading name found; placeholder uses the street address.")
        rec["district"] = district_for(rec["street"], rec["postcode"], rec["lat"], rec["lon"])
        rec["address"] = format_address(rec["street"], rec["number"], rec["suffix"], rec["postcode"])
        if rec["lat"] is not None:
            rec["x"], rec["z"] = xz(rec["lat"], rec["lon"])
            rec["x"] = round(rec["x"], 3)
            rec["z"] = round(rec["z"], 3)
            rec["lat"] = round(rec["lat"], 7)
            rec["lon"] = round(rec["lon"], 7)
        base = slugify(rec["name"])
        sid = base
        n = 2
        while sid in used_ids:
            sid = f"{base}-{n}"
            n += 1
        used_ids.add(sid)
        rec["id"] = sid
        rec["inside_current_map"] = (
            rec["x"] is not None
            and MAP_X0 <= rec["x"] <= MAP_X1
            and MAP_Z0 <= rec["z"] <= MAP_Z1
        )
        rec["notes"] = "; ".join(rec["notes"])
        rec["source"] = "; ".join(rec["source"])
        rec["osm_id"] = (
            f"{rec['osm_type']}/{rec['osm_id']}" if rec.get("osm_id") else None
        )
        out.append(rec)

    out.sort(key=lambda r: (r["district"], r["name"].lower(), r["address"]))
    merge_shops.unplaced = unplaced
    return out


def write_outputs(shops: list[dict], cache: dict) -> None:
    os.makedirs(DESC_DIR, exist_ok=True)
    # Remove old generated descriptors, keep README rewrite.
    for fn in os.listdir(DESC_DIR):
        if fn.endswith(".json"):
            os.remove(os.path.join(DESC_DIR, fn))

    table = []
    for s in shops:
        table.append(
            {
                "id": s["id"],
                "name": s["name"],
                "address": s["address"],
                "district": s["district"],
                "lat": s["lat"],
                "lon": s["lon"],
                "x": s["x"],
                "z": s["z"],
                "osm_id": s["osm_id"],
                "source": s["source"],
                "status": s["status"],
                "confidence": s["confidence"],
                "notes": s["notes"],
                "former_names": s["former_names"],
                "inside_current_map": s["inside_current_map"],
            }
        )
    payload = {
        "origin": {"lat": LAT0, "lon": LON0, "name": "De Waag OSM centroid"},
        "projection": "tools/bake_gtams_a01.py local metres; x east, z south",
        "map_bounds": {"x0": MAP_X0, "x1": MAP_X1, "z0": MAP_Z0, "z1": MAP_Z1},
        "status_codes": STATUS_NAME,
        "count": len(table),
        "unplaced": getattr(merge_shops, "unplaced", []),
        "shops": table,
    }
    with open(OUT_JSON, "w") as f:
        json.dump(payload, f, indent=2, ensure_ascii=False)
        f.write("\n")

    lines = [
        "// Generated by tools/bake_gtams_shops.py. Do not edit by hand.",
        "// Coffeeshop table for later GTAMS inclusion. Do not include this file",
        "// from gridlock.cpp until a shops pass is ready.",
        f"// Origin: Waag OSM centroid {LAT0:.8f} N, {LON0:.8f} E. x east, z south.",
        "// status: 0 open, 1 closed, 2 unknown. Closed shops stay in the table.",
        "",
        "struct GtamsShop {",
        "  const char *id;",
        "  const char *name;",
        "  const char *address;",
        "  const char *district;",
        "  float x, z;",
        "  int status;",
        "};",
        "",
        "static const GtamsShop GTAMS_SHOPS[] = {",
    ]
    for s in shops:
        st = {"open": 0, "closed": 1, "unknown": 2}[s["status"]]
        x = 0.0 if s["x"] is None else s["x"]
        z = 0.0 if s["z"] is None else s["z"]
        lines.append(
            '  {"%s", "%s", "%s", "%s", %.3ff, %.3ff, %d},'
            % (
                c_escape(s["id"]),
                c_escape(s["name"]),
                c_escape(s["address"]),
                c_escape(s["district"]),
                x,
                z,
                st,
            )
        )
    lines.append("};")
    lines.append(f"static const int GTAMS_SHOPS_N = {len(shops)};")
    lines.append("")
    with open(OUT_INC, "w") as f:
        f.write("\n".join(lines))

    facade = known_facade_notes()
    index = []
    for s in shops:
        street = pretty_street(s["street"]) if s["street"] else ""
        extra = facade.get(s["id"], {})
        desc = {
            "id": s["id"],
            "display_name": s["name"],
            "sign_line": s["name"],
            "sign_language_note": "Game UI stays English; the shop sign may keep the Dutch or brand name.",
            "colours": extra.get("colours", "unknown"),
            "entrance_faces": street or "unknown",
            "facade_note": extra.get(
                "facade_note",
                "Street-facing shop front on the named address. Colours are unconfirmed.",
            ),
            "status": s["status"],
            "district": s["district"],
            "address": s["address"],
            "reference_urls": extra.get("reference_urls", []),
            "photo_policy": "No copyrighted photos are stored in the repo.",
        }
        if s["status"] == "closed":
            desc["facade_note"] = (
                "Closed shop. Keep a historical sign only if a later district pass wants the old front. "
                + desc["facade_note"]
            )
        path = os.path.join(DESC_DIR, f"{s['id']}.json")
        with open(path, "w") as f:
            json.dump(desc, f, indent=2, ensure_ascii=False)
            f.write("\n")
        index.append({"id": s["id"], "file": f"{s['id']}.json", "status": s["status"]})
    with open(os.path.join(DESC_DIR, "index.json"), "w") as f:
        json.dump({"count": len(index), "descriptors": index}, f, indent=2)
        f.write("\n")

    with open(SRC_CACHE, "w") as f:
        json.dump(cache, f, indent=2, ensure_ascii=False)

    readme = """# GTAMS coffeeshop data

This folder holds later-use sign descriptors. The canonical location table is
`data/gtams/coffeeshops.json`. The generated C++ table is `src/gtams/shops.inc`.

Do not include `shops.inc` from `src/gridlock.cpp` until a dedicated shops pass
is ready. Other agents are still working on the engine, kit, story, and map
bounds.

## Rebuild

```
python3 tools/bake_gtams_shops.py
```

The baker reads `data/gtams/coffeeshops_src.json` when present, fetches OSM and
the municipal horeca extract when those keys are missing, reads the Amsterdam
Coffeeshop Directory type icons and history chart, geocodes leftover addresses
with PDOK, then rewrites the JSON table, `shops.inc`, and the per-shop
descriptors.

Sources used for the table:

- OpenStreetMap Overpass (`shop=cannabis`, plus cafe nodes only when tags
  clearly identify a coffeeshop)
- Gemeente Amsterdam horeca exploitatievergunning, `zaakSpecificatie=coffeeshop`
- Gemeente Amsterdam gedooglijst 2026
- coffeeshopdirect.com Amsterdam type list and shop-history chart
- PDOK Locatieserver for leftover addresses

`coffeeshops.json` also has an `unplaced` array for directory shops whose
address could not be geocoded confidently. Those rows stay out of `shops.inc`
so they are not drawn at the Waag origin.

## Include later

```cpp
#include "gtams/shops.inc"
```

`GtamsShop` fields:

- `id` — stable slug
- `name` — display / sign name
- `address` — street address
- `district` — honest neighbourhood label
- `x`, `z` — metres from the Waag origin; x east, z south
- `status` — `0` open, `1` closed, `2` unknown

Closed shops stay in the table so older maps and later districts can still
place a historical front. Filter on `status` at runtime if a pass wants only
open shops. Predecessor names at a door that is still open are listed in
`former_names` on the current shop rather than as a second front at the same
coordinates.

Current baseline map bounds are `x -320..320`, `z -340..360`. Shops
outside those bounds are recorded for later districts.

## Descriptors

Each `data/gtams/shops/<id>.json` file is data only: display name, short sign
line, entrance street, facade note, and public reference URLs. Front colours
are filled only when a source supports them; otherwise they stay `unknown`.
Do not download copyrighted photos into the repo.

`index.json` lists every descriptor file.
"""
    with open(README, "w") as f:
        f.write(readme)


def print_summary(shops: list[dict]) -> None:
    by_d = defaultdict(lambda: {"open": 0, "closed": 0, "unknown": 0, "total": 0})
    inside = 0
    low = []
    for s in shops:
        by_d[s["district"]][s["status"]] += 1
        by_d[s["district"]]["total"] += 1
        if s["inside_current_map"]:
            inside += 1
        if s["confidence"] == "low" or s["lat"] is None:
            low.append(s)
    print(f"shops {len(shops)}  inside current map {inside}")
    for d in sorted(by_d):
        c = by_d[d]
        print(f"  {d}: {c['total']} (open {c['open']}, closed {c['closed']}, unknown {c['unknown']})")
    if low:
        print("low confidence:")
        for s in low:
            print(" ", s["id"], s["name"], s["address"], s["confidence"])
    unplaced = getattr(merge_shops, "unplaced", [])
    if unplaced:
        print("could not place confidently:")
        for s in unplaced:
            print(" ", s["name"], s["address"], s["status"])


def main() -> None:
    cache = load_or_fetch_sources()
    shops = merge_shops(cache)
    write_outputs(shops, cache)
    print_summary(shops)


if __name__ == "__main__":
    main()
