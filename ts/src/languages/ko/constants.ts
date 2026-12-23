import { DEFAULT_CHARACTERS, type Characters } from "../../steps/normalize.ts";
import type { Terms } from "../../steps/terms.ts";
import { beforeNumber, type Readings } from "../../text/readings.ts";

// The default classes, full-width ASCII as ASCII (１２３ -> 123), and units written as one square character
export const CHARACTERS: Characters = [
  ...DEFAULT_CHARACTERS,
  ...Array.from({ length: 0xff5e - 0xff01 + 1 }, (_, k) => ({
    characters: String.fromCodePoint(0xff01 + k),
    canonical: String.fromCodePoint(0x21 + k),
  })),
  { characters: "−", canonical: "-" }, { characters: "〜", canonical: "~" }, { characters: "∼", canonical: "~" },
  { characters: "￦", canonical: "₩" }, { characters: "º", canonical: "°" }, { characters: "ℓ", canonical: "L" },
  { characters: "㎞", canonical: "km" }, { characters: "㎏", canonical: "kg" }, { characters: "㎝", canonical: "cm" },
  { characters: "㎜", canonical: "mm" }, { characters: "㎡", canonical: "m²" }, { characters: "㎢", canonical: "km²" },
  { characters: "㎥", canonical: "m³" }, { characters: "㎖", canonical: "ml" }, { characters: "㎎", canonical: "mg" },
  { characters: "㏊", canonical: "ha" }, { characters: "㎾", canonical: "kW" }, { characters: "㎿", canonical: "MW" },
  { characters: "㎒", canonical: "MHz" }, { characters: "㎓", canonical: "GHz" }, { characters: "㎐", canonical: "Hz" },
  { characters: "㎈", canonical: "cal" }, { characters: "㎉", canonical: "kcal" },
  { characters: "㎧", canonical: "m/s" },
];

// Sino-Korean digits (K2.1): "3.05" -> "삼 점 영오"
export const DIGITS = ["영", "일", "이", "삼", "사", "오", "육", "칠", "팔", "구"] as const;
// 0 in a phone number or a code (K9): "010" -> "공일공"
export const CODE_ZERO = "공";
// Units of each digit of a group of four, and of each group, with a space after 만, 억, 조 (K2.3)
export const DIGIT_UNITS = ["", "십", "백", "천"] as const;
export const GROUP_UNITS = ["", "만", "억", "조", "경"] as const;
// Scale words written after digits, read as part of the number (K2.4): "83만8천" -> "팔십삼만 팔천"
export const SMALL_SCALES = "십백천";
export const LARGE_SCALES = "만억조경";

// Native numbers (K3): standalone, before a counter, and the tens: "21명" -> "스물한 명"
export const NATIVE = ["", "하나", "둘", "셋", "넷", "다섯", "여섯", "일곱", "여덟", "아홉"] as const;
export const NATIVE_COUNTING = ["", "한", "두", "세", "네", "다섯", "여섯", "일곱", "여덟", "아홉"] as const;
export const NATIVE_TENS = ["", "열", "스물", "서른", "마흔", "쉰", "예순", "일흔", "여든", "아흔"] as const;
export const TWENTY = "스무"; // 20 before a counter
export const FIRST = "첫"; // 1 before 번째 and 째: "첫 번째", "첫째"
// Fused ranges of small native counts (K3.5): "2~3개" -> "두세 개"
export const NATIVE_PAIRS = ["", "한두", "두세", "서너", "네다섯", "대여섯", "예닐곱"] as const;

// Months as one word (K5.1)
export const MONTHS = [
  "", "일월", "이월", "삼월", "사월", "오월", "유월", "칠월", "팔월", "구월", "시월", "십일월", "십이월",
] as const;

export const POINT = "점";
export const NEGATIVE = "마이너스";
export const BELOW_ZERO = "영하"; // A negative temperature (K7.4)
export const RANGE_FROM = "에서"; // K8.1
export const SCORE = "대"; // K8.2
export const FRACTION = "분의"; // K7.3
export const OF = "의"; // A sub-number: "173-7" -> "백칠십삼의 칠"
export const PLUS = "플러스";
export const TIMES = "곱하기";
export const DIVIDED = "나누기";
export const SUBTRACTED = "빼기";
export const PERCENT_WORD = "퍼센트";
export const POWER = "승"; // "1.5e-3" -> "일 점 오 곱하기 십의 마이너스 삼 승"
export const PER = "당"; // "100 MB/s" -> "초당 백 메가바이트"
export const AND = "앤드";
export const HASHTAG = "해시태그"; // # before a word (K8.3): "#여행" -> "해시태그여행"
export const COMPANY = "주식회사"; // ㈜, (주)
export const COMPANY_SHORT = "(주)";

export const YEAR = "년";
export const DAY = "일";
export const HOUR = "시";
export const MINUTE = "분";
export const SECOND = "초";
export const HOURS = "시간";
export const REGNAL = "세"; // "엘리자베스 2세" -> "엘리자베스 이세"
export const ORDINAL = "번째";
export const ORDINAL_SHORT = "째";
export const ABOUT = "여"; // "100여명" -> "백여 명"
export const PREFIX = "제"; // "제3차" -> "제삼 차"
export const MONTH = "월";
export const MACHINES = "대"; // "3대" -> "세 대"; also a score (SCORE) and an age decade ("20대")
export const NUMBER = "번"; // A count of times, or a number's name (K4.2)
export const PIECE = "개";
export const COUNTRIES = "개국";
export const GAMES = "경기"; // Not 경, the scale: "3경기" -> "세 경기"
export const QUARTER = "분기"; // "3/4분기" -> "삼사 분기"
export const BIRTH_YEAR = "년생"; // "88년생" -> "팔팔 년생"
export const DEGREES = "도"; // A temperature: "-5도" -> "영하 오 도"
// The news agency: "뉴스1" -> "뉴스원", but "뉴스일" in a photo credit ("2021.10.1/뉴스1")
export const NEWS_AGENCY = "뉴스1";
export const NEWS_AGENCY_NAME = "뉴스원";
export const NEWS_AGENCY_CREDIT = "뉴스일";

// Counters that take native numbers from 1 to 99 (K3.2). 대 after a multiple of ten counts ages, in Sino-Korean ("20대");
// 시 is native only from 1 to 12 (K6.1); 번 names a number before NUMBERED_NOUNS (K4.2).
export const NATIVE_COUNTERS = [
  "명", "사람", "개", "살", "마리", "권", "잔", "대", "그루", "채", "척", "곳", "가지", "시간", "시",
  "번", "달", "벌", "켤레", "송이", "장", "병", "통", "군데", "마디", "바퀴", "배", "차례", "번째", "째",
  "발", "곡", "편", "쌍", "그릇", "자루", "알", "방울", "경기", "골", "개국",
  "개사", "표", "칸", "박스", "타임", "개동", "도움", "팀", "끼", "종류", "과목", "가구",
] as const;
// Counters and units that take Sino-Korean numbers, separated from the number by a space (K4.1, K4.4)
export const SINO_COUNTERS = [
  "년대", "년", "일째", "일", "분기", "분", "초", "원", "층", "호", "회", "세기", "세", "위", "등", "차",
  "학년", "주년", "주", "개월", "퍼센트", "도", "점", "건", "박", "달러", "유로", "엔", "위안",
  "파운드", "킬로미터", "미터", "센티미터", "밀리미터", "킬로그램", "그램", "톤", "리터", "평", "킬로",
  "포인트", "인분", "승", "패", "월", "타", "실", "쪽", "루", "개년",
] as const;
// Words after a counter that keep it a counter: particles and endings (else the counter starts a word: "2시즌")
export const PARTICLES = [
  "은", "는", "이", "가", "을", "를", "에", "의", "도", "만", "과", "와", "로", "으로", "씩", "쯤", "께",
  "부터", "까지", "동안", "짜리", "밖에", "이상", "이하", "이내", "미만", "초과", "정도", "가량", "간", "당",
  "마다", "뿐", "보다", "째", "여", "전", "후", "차", "내", "대", "이나", "나", "라", "이라", "였", "이었",
  "인", "경", "엔", "이며", "며", "이고", "고", "에서", "한테", "된", "하는", "하고", "치", "꼴", "다", "이다", "말", "초", "중", "중순", "초순", "하순",
] as const;
// Particles after 번 that make it a number's name: "1번으로", "1번이"
export const NAME_PARTICLES: readonly string[] = ["이", "으로", "을", "은", "이었", "인", "이며", "이고"];
// Nouns after 번 that make it a number, not a count of times (K4.2): "3번 출구" -> "삼 번 출구"
export const NUMBERED_NOUNS = [
  "출구", "선수", "타자", "버스", "게이트", "홀", "트랙", "국도", "고속도로", "채널", "방", "테이블", "문제",
  "항목", "조항", "타석", "마을버스", "노선", "승강장", "플랫폼", "좌석", "레인", "코스", "후보", "기호", "환자", "확진자", "시드",
] as const;
// Names before a regnal number (K10.3): "루이 14세" -> "루이 십사세"
export const REGNAL_NAMES = [
  "엘리자베스", "루이", "프란치스코", "헨리", "나폴레옹", "찰스", "조지", "에드워드", "윌리엄", "빌헬름",
  "프리드리히", "알렉산드르", "니콜라이", "표트르", "카를", "펠리페", "후안", "레오", "요한", "바오로",
  "베네딕토", "비오", "그레고리오", "이반", "리처드", "제임스", "메리", "빅토리아", "구스타프", "크리스티안",
  "하랄", "올라프", "압둘라", "살만", "무함마드", "마리아", "알폰소", "카를로스", "필리프", "오토", "앙리",
] as const;
// Days named by their date, read digit by digit (K5.6): "6·25" -> "육이오", "4.19" -> "사일구"
export const NAMED_DAYS: readonly [number, number][] = [
  [3, 1], [4, 3], [4, 16], [4, 19], [5, 16], [5, 18], [6, 10], [6, 25], [8, 15],
];
// Days named by their date, read as the date: "4·15", "4.15총선" -> "사월 십오 일"
export const DATE_DAYS: readonly [number, number][] = [[4, 15]];
// Numbers read digit by digit (K9): "112", "119"
export const SERVICE_NUMBERS: readonly number[] = [112, 114, 119, 128];
// Words after a spaced counter that keep 대 a count: "2대 이상"
export const AMOUNTS = ["이상", "이하", "미만", "이내", "정도", "가량"] as const;
// Words before a number that make 대 a count of vehicles or machines, never an age or a rank (K3.2): "자동차 3대" ->
// "자동차 세 대", "드론 50대를" -> "드론 쉰 대를", "최대 30대까지" -> "최대 서른 대까지"
// Words before a hyphenated number that make it a code, digit by digit, not a range: "번호 2026-77", "#2026-77"
export const CODE_CUES: readonly string[] = ["넘버", "번호"];
export const MACHINE_WORDS: readonly string[] = [
  "자동차", "차", "차량", "승용차", "소방차", "구급차", "버스", "트럭", "택시", "오토바이", "자전거",
  "열차", "기차", "전동차", "트랙터", "굴착기", "크레인", "전차", "탱크", "비행기", "항공기", "여객기",
  "전투기", "폭격기", "헬기", "헬리콥터", "드론", "선박", "화물선", "함정", "군함", "잠수함", "기계",
  "장비", "로봇", "컴퓨터", "노트북", "서버", "휴대폰", "스마트폰", "카메라", "피아노", "냉장고",
  "세탁기", "에어컨", "엘리베이터", "최대", "최소", "모두", "총",
];
// Native counters read native only up to a number, Sino-Korean above it: "12개국" -> "열두 개국", "57개국" ->
// "오십칠 개국"
export const NATIVE_LIMITS: ReadonlyMap<string, number> = new Map([
  ["개국", 19], ["경기", 19], ["골", 19], ["가구", 19],
]);
// Words whose number is read digit by digit (K1.3): "코로나19" -> "코로나일구"
// Roman numerals in Latin letters, read as numbers when they stand alone (K10.3): "II" -> "이"
export const ROMANS = ["II", "III", "IV", "VI", "VII", "VIII", "IX", "XI", "XII"] as const;
// Comparisons before a number, read after it: "<10" -> "십 미만"
export const COMPARISONS: readonly [string, string][] = [
  ["<=", "이하"], [">=", "이상"], ["<", "미만"], [">", "초과"], ["≤", "이하"], ["≥", "이상"],
];
// Relations between numbers, read after the second one: "10 > 5" -> "십은 오보다 크다"; = with the topic only:
// "1=1" -> "일은 일" (K8.3)
export const RELATIONS: readonly [string, string][] = [
  ["=", ""], ["<=", "작거나 같다"], [">=", "크거나 같다"], ["≤", "작거나 같다"], ["≥", "크거나 같다"],
  ["<", "작다"], [">", "크다"], ["≠", "같지 않다"],
];
// Fraction characters the normalizer leaves: "⅛" -> "팔분의 일"
export const FRACTION_CHARACTERS: readonly [string, number, number][] = [
  ["⅐", 1, 7], ["⅑", 1, 9], ["⅒", 1, 10], ["⅕", 1, 5], ["⅖", 2, 5], ["⅗", 3, 5], ["⅘", 4, 5], ["⅙", 1, 6],
  ["⅚", 5, 6], ["⅛", 1, 8], ["⅜", 3, 8], ["⅝", 5, 8], ["⅞", 7, 8],
];
// Video resolutions, whose p reads 피, not 포인트: "1080p" -> "천팔십 피"
export const RESOLUTIONS = [144, 240, 360, 480, 720, 1080, 1440, 2160, 4320];
export const PROGRESSIVE = "피";
export const APPROXIMATELY = "약"; // "~50", "≈ 3.14" -> "약 오십", "약 삼 점 일사"
export const WITH = "과"; // After a final consonant: "칠과 삼분의 일"
export const WITH_OPEN = "와"; // After a vowel: "사와 삼분의 이"
export const TOPIC = "은"; // After a final consonant: "십은 오보다 크다"
export const TOPIC_OPEN = "는"; // After a vowel: "오는 오"
export const THAN = "보다"; // "십은 오보다 크다"
export const DIGIT_WORDS = ["코로나", "COVID-", "Covid-", "covid-"] as const;

// Currencies written before a number (K8.4)
export interface Currency {
  symbol: string;
  name: string;
}
export const CURRENCIES: readonly Currency[] = [
  { symbol: "US$", name: "달러" }, { symbol: "HK$", name: "홍콩달러" }, { symbol: "$", name: "달러" },
  { symbol: "€", name: "유로" }, { symbol: "£", name: "파운드" }, { symbol: "¥", name: "엔" },
  { symbol: "₩", name: "원" }, { symbol: "USD", name: "달러" }, { symbol: "EUR", name: "유로" },
  { symbol: "KRW", name: "원" }, { symbol: "JPY", name: "엔" },
];

// Units written after a number (K10.1)
export interface Unit {
  symbol: string;
  word: string;
  per: string; // Read before the number
}
const unit = (symbol: string, word: string, per = ""): Unit => ({ symbol, word, per });
export const UNITS: readonly Unit[] = [
  unit("km/h", "킬로미터", "시속"), unit("m/s", "미터", "초속"), unit("m/s²", "미터 매 초 제곱"), unit("km²", "제곱킬로미터"), unit("m²", "제곱미터"),
  unit("cm²", "제곱센티미터"), unit("mm²", "제곱밀리미터"), unit("m³", "세제곱미터"), unit("cm³", "세제곱센티미터"),
  unit("mm³", "세제곱밀리미터"), unit("ha", "헥타르"), unit("kg", "킬로그램"), unit("mg", "밀리그램"),
  unit("g", "그램"), unit("km", "킬로미터"), unit("cm", "센티미터"), unit("mm", "밀리미터"), unit("nm", "나노미터"),
  unit("m", "미터"), unit("ml", "밀리리터"), unit("mL", "밀리리터"), unit("L", "리터"), unit("l", "리터"), unit("t", "톤"), unit("cc", "시시"),
  unit("kcal", "킬로칼로리"), unit("cal", "칼로리"), unit("℃", "도"), unit("°C", "도"), unit("℉", "도", "화씨"),
  unit("°F", "도", "화씨"), unit("°", "도"), unit("kWh", "킬로와트시"), unit("kW", "킬로와트"), unit("MW", "메가와트"),
  unit("GW", "기가와트"), unit("W", "와트"), unit("V", "볼트"), unit("mAh", "밀리암페어시"), unit("Hz", "헤르츠"),
  unit("kHz", "킬로헤르츠"), unit("MHz", "메가헤르츠"), unit("GHz", "기가헤르츠"), unit("KB", "킬로바이트"), unit("kB", "킬로바이트"),
  unit("MB", "메가바이트"), unit("GB", "기가바이트"), unit("TB", "테라바이트"), unit("Mbps", "메가비피에스"),
  unit("Gbps", "기가비피에스"), unit("ppm", "피피엠"), unit("dB", "데시벨"), unit("ms", "밀리초"),
  unit("%p", "퍼센트포인트"), unit("%P", "퍼센트포인트"), unit("%", "퍼센트"), unit("p", "포인트"), unit("kg·m", "킬로그램미터"), unit("kg∙m", "킬로그램미터"),
  unit("rpm", "알피엠"), unit("μg", "마이크로그램"), unit("µg", "마이크로그램"), unit("‰", "퍼밀"), unit("€", "유로"), unit("¢", "센트"),
  unit("K", "켈빈"), // Only apart from its number: "273 K", but "4K"
];

export const SYMBOLS: Readings = {
  "±": ["플러스마이너스"], "÷": ["나누기"], "₩": ["원"], "%": ["퍼센트"], "℃": ["도"], "²": ["의 제곱"], "³": ["의 세제곱"], "$": ["달러"], "€": ["유로"], "№": ["넘버"],
};

export const TERMS: Terms = {
  abbreviations: { "#": [{ words: "넘버", when: beforeNumber }] },
  // The scheme read, the hyphen and www as written (K11.1): "https://www.event-us.kr" -> "https 콜론 슬래시 슬래시 www
  // 점 event-us 점 kr"
  web: { dot: "점", at: "골뱅이", slash: "슬래시", underscore: "언더바", backslash: "백슬래시", colon: "콜론", tilde: "물결표",
    digits: ["공", "일", "이", "삼", "사", "오", "육", "칠", "팔", "구"],
    cut: true,
    www: "www",
    numbers: true,
    scheme: true,
  },
};
