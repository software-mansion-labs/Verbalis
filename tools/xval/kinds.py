"""The kinds of things Verbalis reads, as patterns for picking pool sentences (pick.py) and scoring them (score.py).

SHARED holds the patterns every language needs; LANGUAGES adds each language's own (month names, time words,
ordinal markers, abbreviations, units, regnal names). A pattern is a regular expression searched in a sentence; a
sentence can match several kinds. Add a language by adding its entry; add a one-off kind with pick.py --kind.
"""

# Digits in the scripts the languages write them in: 0-9, Arabic-Indic, Eastern Arabic-Indic, full-width
DIGIT = r"[0-9٠-٩۰-۹０-９]"

SHARED = {
    "digit": DIGIT,
    "decimal": rf"{DIGIT}[.,٫]{DIGIT}",
    "grouped": rf"{DIGIT}[.  ,٬]{DIGIT}{{3}}\b",
    "percent": rf"{DIGIT}\s?[%٪％‰]",
    "money symbol": rf"[€$£¥₺﷼]\s?{DIGIT}|{DIGIT}\s?[€$£¥₺]",
    "range or score": rf"{DIGIT}{{1,4}}\s?[-–]\s?{DIGIT}{{1,4}}",
    "time": rf"\b{DIGIT}{{1,2}}[:.]{DIGIT}{{2}}\b",
    "numeric date": rf"\b{DIGIT}{{1,2}}[-/.]{DIGIT}{{1,2}}[-/.]{DIGIT}{{2,4}}\b|\b{DIGIT}{{4}}-{DIGIT}{{2}}-{DIGIT}{{2}}\b",
    "fraction": rf"\b{DIGIT}{{1,2}}/{DIGIT}{{1,2}}\b|[½¼¾⅓]",
    "negative": rf"(^|\s)[-−]{DIGIT}",
    "phone": rf"\+{DIGIT}{{2,3}}[\s-]?{DIGIT}|\b0{DIGIT}{{1,3}}[\s-]?{DIGIT}{{3}}[\s-]?{DIGIT}{{2,4}}\b",
    "web or email": r"www\.|https?://|\b\w+@\w+\.\w+|\b\w+\.(com|org|net|eu)\b",
    "code": rf"\b[A-Z]{{1,5}}-?{DIGIT}{{1,4}}[a-z]?\b",
    "unit": rf"{DIGIT}\s?(km|kg|cm|mm|ml|m²|m2|m³|km²|km/h|°C|°F|kWh|MW|GW|GB|MB|TB|ha|mg|µg|dB)\b",
    "degree": rf"{DIGIT}\s?°",
    "symbol": r"\s[&=+]\s|#\w|§|±|≈|~\s?\d|[<>]\s?\d",
    "roman numeral": r"\b(?=[IVXLC]{2,}\b)C{0,3}(XC|XL|L?X{0,3})(IX|IV|V?I{0,3})\b",
    "ordinal suffix": rf"\b{DIGIT}+\.?(st|nd|rd|th|e|er|de|ste|nci|ncı|ncü|ncu|\.)\s",
    "decade": rf"'{DIGIT}0|{DIGIT}0'?s\b",
    "long number": rf"\b{DIGIT}{{5,}}\b",
}

LANGUAGES = {
    "nl": {
        "date with month": rf"{DIGIT}{{1,2}} (januari|februari|maart|april|mei|juni|juli|augustus|september|oktober|november|december)",
        "time word": rf"{DIGIT}\s?(uur|u)\b",
        "ordinal": rf"\b{DIGIT}+(e|ste|de)\b",
        "decade word": rf"jaren '?{DIGIT}0|{DIGIT}0er",
        "abbreviation": r"\b(o\.a\.|bijv\.|bv\.|ca\.|nr\.|dhr\.|mevr\.|t/m|enz\.|d\.w\.z\.|i\.p\.v\.|m\.b\.t\.|t\.o\.v\.|blz\.|mr\.|dr\.|prof\.|St\.)",
        "scale": rf"{DIGIT}\s?(miljoen|miljard|mln|mld|k)\b",
        "money word": rf"{DIGIT}\s?(euro|dollar|cent)\b",
        "regnal": r"\b(Willem|Karel|Lodewijk|Filips|paus \w+) [IVX]+\b",
    },
    "nb": {
        "date with month": rf"{DIGIT}{{1,2}}\. (januar|februar|mars|april|mai|juni|juli|august|september|oktober|november|desember)",
        "time word": rf"\bkl\.? ?{DIGIT}|{DIGIT}[.:]{DIGIT}{{2}}",
        "ordinal": rf"\b{DIGIT}+\. [a-zæøå]",
        "abbreviation": r"\b(bl\.a\.|f\.eks\.|ca\.|nr\.|kr\.|mill\.|mrd\.|osv\.|dvs\.|pga\.|ift\.|evt\.|jf\.|ifm\.)",
        "scale": rf"{DIGIT}\s?(millioner|million|milliarder|milliard|mill\.|mrd\.)",
        "money word": rf"{DIGIT}\s?(kroner|kr\.?|NOK|euro|dollar)\b",
        "regnal": r"\b(Olav|Haakon|Harald|Christian|Frederik|Karl|Oscar|Magnus) [IVX]+\b",
    },
    "sv": {
        "date with month": rf"{DIGIT}{{1,2}} (januari|februari|mars|april|maj|juni|juli|augusti|september|oktober|november|december)",
        "time word": rf"\bkl\.? ?{DIGIT}|{DIGIT}[.:]{DIGIT}{{2}}",
        "ordinal": rf"\b{DIGIT}+:(a|e)\b",
        "abbreviation": r"\b(bl\.a\.|t\.ex\.|ca\.|nr\.|kr\.|milj\.|mdr\.|osv\.|dvs\.|pga\.|s\.k\.|fr\.o\.m\.|t\.o\.m\.|jfr\.)",
        "scale": rf"{DIGIT}\s?(miljoner|miljon|miljarder|miljard|milj\.|mdr\.)",
        "money word": rf"{DIGIT}\s?(kronor|kr\.?|SEK|euro|dollar)\b",
        "regnal": r"\b(Gustav|Karl|Carl|Erik|Johan|Oscar|Kristina) [IVX]+\b",
        "decade word": rf"\b{DIGIT}{{2,4}}-tal(et|ets)?\b",
    },
    "da": {
        "date with month": rf"{DIGIT}{{1,2}}\. (januar|februar|marts|april|maj|juni|juli|august|september|oktober|november|december)",
        "time word": rf"\bkl\.? ?{DIGIT}|{DIGIT}[.:]{DIGIT}{{2}}",
        "ordinal": rf"\b{DIGIT}+\. [a-zæøå]",
        "abbreviation": r"\b(bl\.a\.|f\.eks\.|ca\.|nr\.|kr\.|mio\.|mia\.|osv\.|dvs\.|pga\.|jf\.|evt\.|hhv\.)",
        "scale": rf"{DIGIT}\s?(millioner|million|milliarder|milliard|mio\.|mia\.)",
        "money word": rf"{DIGIT}\s?(kroner|kr\.?|DKK|euro|dollar)\b",
        "regnal": r"\b(Christian|Frederik|Margrethe|Valdemar|Erik|Knud) [IVX]+\b",
    },
    "is": {
        "date with month": rf"{DIGIT}{{1,2}}\. (janúar|febrúar|mars|apríl|maí|júní|júlí|ágúst|september|október|nóvember|desember)",
        "time word": rf"\bkl\.? ?{DIGIT}|{DIGIT}[.:]{DIGIT}{{2}}",
        "ordinal": rf"\b{DIGIT}+\. [a-záðéíóúýþæö]",
        "abbreviation": r"\b(t\.d\.|o\.s\.frv\.|þ\.e\.|m\.a\.|u\.þ\.b\.|kr\.|nr\.|millj\.|ma\.)",
        "scale": rf"{DIGIT}\s?(milljónir|milljón|milljarðar|milljarður|millj\.|ma\.)",
        "money word": rf"{DIGIT}\s?(krónur|króna|kr\.?|ISK|evrur|dollara)\b",
        "regnal": r"\b(Kristján|Friðrik|Ólafur|Hákon) [IVX]+\b",
        "decade word": rf"\b{DIGIT}{{1,2}}\. áratug|\b{DIGIT}{{4}}s\b",
    },
    "cs": {
        "date with month": rf"{DIGIT}{{1,2}}\. ?(ledna|února|března|dubna|května|června|července|srpna|září|října|listopadu|prosince)",
        "time word": rf"{DIGIT}[.:]{DIGIT}{{2}}|{DIGIT}\s?(hod\.|hodin)",
        "ordinal": rf"\b{DIGIT}+\. [a-zá-ž]",
        "abbreviation": r"\b(tj\.|tzv\.|např\.|atd\.|apod\.|resp\.|mj\.|cca|č\.|str\.|Kč|mil\.|mld\.|tis\.|r\.)",
        "scale": rf"{DIGIT}\s?(milionů|miliony|milion|miliard|miliardy|mil\.|mld\.|tis\.)",
        "money word": rf"{DIGIT}\s?(Kč|korun|koruny|eur|dolarů)\b",
        "regnal": r"\b(Karel|Václav|Přemysl|Otakar|Jiří|Rudolf|Ferdinand|Josef) [IVX]+\b",
        "decade word": rf"\b{DIGIT}0\. l[eé]t",
    },
    "tr": {
        "date with month": rf"{DIGIT}{{1,2}} (Ocak|Şubat|Mart|Nisan|Mayıs|Haziran|Temmuz|Ağustos|Eylül|Ekim|Kasım|Aralık)",
        "time word": rf"{DIGIT}[.:]{DIGIT}{{2}}|saat {DIGIT}",
        "ordinal": rf"\b{DIGIT}+\. [a-zçğıöşü]|{DIGIT}+'(inci|ıncı|üncü|uncu|nci|ncı|ncü|ncu)",
        "suffix": rf"{DIGIT}+['’](de|da|te|ta|den|dan|ten|tan|e|a|ye|ya|i|ı|u|ü|in|ın|un|ün|le|la|lik|lık|lük|luk|ler|lar)\b",
        "abbreviation": r"\b(vb\.|vs\.|örn\.|yy\.|TL|Dr\.|Prof\.|Av\.|Doç\.|bkz\.)",
        "scale": rf"{DIGIT}\s?(milyon|milyar|bin|trilyon)\b",
        "money word": rf"{DIGIT}\s?(lira|TL|dolar|avro|euro)\b",
        "percent before": rf"%\s?{DIGIT}",
        "regnal": r"\b(Mehmed|Mehmet|Murad|Murat|Selim|Süleyman|Mahmud|Abdülhamid|Osman) [IVX]+\b|\b[IVX]+\. (Mehme[dt]|Mura[dt]|Selim|Süleyman|Mahmu[dt]|Abdülhami[dt]|Osman|Bayezid|Beyazıt|Mustafa|Ahme[dt])\b",
    },
    "ar": {
        "date with month": rf"{DIGIT}{{1,2}} (يناير|فبراير|مارس|أبريل|إبريل|مايو|يونيو|يوليو|أغسطس|سبتمبر|أكتوبر|نوفمبر|ديسمبر|كانون|شباط|آذار|نيسان|أيار|حزيران|تموز|آب|أيلول|تشرين)",
        "arabic-indic digit": r"[٠-٩۰-۹]",
        "time word": rf"الساعة {DIGIT}|{DIGIT}[:.]{DIGIT}{{2}}",
        "scale": rf"{DIGIT}\s?(مليون|ملايين|مليار|مليارات|ألف|آلاف)",
        "money word": rf"{DIGIT}\s?(دولار|يورو|ريال|درهم|دينار|جنيه|ليرة)",
        "percent word": rf"{DIGIT}\s?(في المائة|في المئة|بالمائة|بالمئة)",
        "hijri": rf"{DIGIT}\s?هـ",
    },
}
