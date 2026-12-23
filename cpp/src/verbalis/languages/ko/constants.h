#pragma once

#include <verbalis/steps/normalize.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/readings.h>

#include <array>
#include <string>
#include <utility>

namespace verbalis::languages::ko {

using ::verbalis::steps::Characters;
using ::verbalis::steps::Terms;

// The default classes, full-width ASCII as ASCII (１２３ -> 123), and units written as one square character
inline const Characters kCharacters = [] {
  Characters characters = ::verbalis::steps::kDefaultCharacters;
  for (char32_t c = U'！'; c <= U'～'; c++) {
    characters.push_back({std::u32string(1, c), std::u32string(1, c - 0xFEE0)});
  }
  characters.insert(characters.end(), {
    {U"−", U"-"}, {U"〜", U"~"}, {U"∼", U"~"}, {U"￦", U"₩"}, {U"º", U"°"}, {U"ℓ", U"L"},
    {U"㎞", U"km"}, {U"㎏", U"kg"}, {U"㎝", U"cm"}, {U"㎜", U"mm"}, {U"㎡", U"m²"}, {U"㎢", U"km²"}, {U"㎥", U"m³"},
    {U"㎖", U"ml"}, {U"㎎", U"mg"}, {U"㏊", U"ha"}, {U"㎾", U"kW"}, {U"㎿", U"MW"}, {U"㎒", U"MHz"}, {U"㎓", U"GHz"},
    {U"㎐", U"Hz"}, {U"㎈", U"cal"}, {U"㎉", U"kcal"}, {U"㎧", U"m/s"}
  });
  return characters;
}();

// Sino-Korean digits (K2.1): "3.05" -> "삼 점 영오"
inline const std::array<std::u32string, 10> kDigits = {U"영", U"일", U"이", U"삼", U"사", U"오", U"육", U"칠", U"팔", U"구"};
// 0 in a phone number or a code (K9): "010" -> "공일공"
inline const std::u32string kCodeZero = U"공";
// Units of each digit of a group of four, and of each group, with a space after 만, 억, 조 (K2.3)
inline const std::array<std::u32string, 4> kDigitUnits = {U"", U"십", U"백", U"천"};
inline const std::array<std::u32string, 5> kGroupUnits = {U"", U"만", U"억", U"조", U"경"};
// Scale words written after digits, read as part of the number (K2.4): "83만8천" -> "팔십삼만 팔천"
inline constexpr std::u32string_view kSmallScales = U"십백천";
inline constexpr std::u32string_view kLargeScales = U"만억조경";

// Native numbers (K3): standalone, before a counter, and the tens: "21명" -> "스물한 명"
inline const std::array<std::u32string, 10> kNative = {U"", U"하나", U"둘", U"셋", U"넷", U"다섯", U"여섯", U"일곱", U"여덟", U"아홉"};
inline const std::array<std::u32string, 10> kNativeCounting = {U"", U"한", U"두", U"세", U"네", U"다섯", U"여섯", U"일곱", U"여덟", U"아홉"};
inline const std::array<std::u32string, 10> kNativeTens = {U"", U"열", U"스물", U"서른", U"마흔", U"쉰", U"예순", U"일흔", U"여든", U"아흔"};
inline const std::u32string kTwenty = U"스무"; // 20 before a counter
inline const std::u32string kFirst = U"첫";    // 1 before 번째 and 째: "첫 번째", "첫째"
// Fused ranges of small native counts (K3.5): "2~3개" -> "두세 개"
inline const std::array<std::u32string, 7> kNativePairs = {U"", U"한두", U"두세", U"서너", U"네다섯", U"대여섯", U"예닐곱"};

// Months as one word (K5.1)
inline const std::array<std::u32string, 13> kMonths = {
  U"", U"일월", U"이월", U"삼월", U"사월", U"오월", U"유월", U"칠월", U"팔월", U"구월", U"시월", U"십일월", U"십이월"
};

inline const std::u32string kPoint = U"점";
inline const std::u32string kNegative = U"마이너스";
inline const std::u32string kBelowZero = U"영하"; // A negative temperature (K7.4)
inline const std::u32string kRangeFrom = U"에서"; // K8.1
inline const std::u32string kScore = U"대";       // K8.2
inline const std::u32string kFraction = U"분의";  // K7.3
inline const std::u32string kOf = U"의"; // A sub-number: "173-7" -> "백칠십삼의 칠"
inline const std::u32string kPlus = U"플러스";
inline const std::u32string kTimes = U"곱하기";
inline const std::u32string kDivided = U"나누기";
inline const std::u32string kSubtracted = U"빼기";
inline const std::u32string kPercentWord = U"퍼센트";
inline const std::u32string kPower = U"승"; // "1.5e-3" -> "일 점 오 곱하기 십의 마이너스 삼 승"
inline const std::u32string kPer = U"당"; // "100 MB/s" -> "초당 백 메가바이트"
inline const std::u32string kAnd = U"앤드";
inline const std::u32string kHashtag = U"해시태그"; // # before a word (K8.3): "#여행" -> "해시태그여행"
inline const std::u32string kCompany = U"주식회사"; // ㈜, (주)
inline const std::u32string kCompanyShort = U"(주)";

inline const std::u32string kYear = U"년";
inline const std::u32string kDay = U"일";
inline const std::u32string kHour = U"시";
inline const std::u32string kMinute = U"분";
inline const std::u32string kSecond = U"초";
inline const std::u32string kHours = U"시간";
inline const std::u32string kRegnal = U"세"; // "엘리자베스 2세" -> "엘리자베스 이세"
inline const std::u32string kOrdinal = U"번째";
inline const std::u32string kOrdinalShort = U"째";
inline const std::u32string kAbout = U"여"; // "100여명" -> "백여 명"
inline const std::u32string kPrefix = U"제"; // "제3차" -> "제삼 차"
inline const std::u32string kMonth = U"월";
inline const std::u32string kMachines = U"대";  // "3대" -> "세 대"; also a score (kScore) and an age decade ("20대")
inline const std::u32string kNumber = U"번";    // A count of times, or a number's name (K4.2)
inline const std::u32string kPiece = U"개";
inline const std::u32string kCountries = U"개국";
inline const std::u32string kGames = U"경기";   // Not 경, the scale: "3경기" -> "세 경기"
inline const std::u32string kQuarter = U"분기"; // "3/4분기" -> "삼사 분기"
inline const std::u32string kBirthYear = U"년생"; // "88년생" -> "팔팔 년생"
inline const std::u32string kDegrees = U"도";   // A temperature: "-5도" -> "영하 오 도"
// The news agency: "뉴스1" -> "뉴스원", but "뉴스일" in a photo credit ("2021.10.1/뉴스1")
inline const std::u32string kNewsAgency = U"뉴스1";
inline const std::u32string kNewsAgencyName = U"뉴스원";
inline const std::u32string kNewsAgencyCredit = U"뉴스일";

// Counters that take native numbers from 1 to 99 (K3.2). 대 after a multiple of ten counts ages, in Sino-Korean ("20대");
// 시 is native only from 1 to 12 (K6.1); 번 names a number before kNumberedNouns (K4.2).
inline const auto kNativeCounters = std::to_array<std::u32string>({
  U"명", U"사람", U"개", U"살", U"마리", U"권", U"잔", U"대", U"그루", U"채", U"척", U"곳", U"가지", U"시간", U"시",
  U"번", U"달", U"벌", U"켤레", U"송이", U"장", U"병", U"통", U"군데", U"마디", U"바퀴", U"배", U"차례", U"번째", U"째",
  U"발", U"곡", U"편", U"쌍", U"그릇", U"자루", U"알", U"방울", U"경기", U"골", U"개국",
  U"개사", U"표", U"칸", U"박스", U"타임", U"개동", U"도움", U"팀", U"끼", U"종류", U"과목", U"가구"
});
// Counters and units that take Sino-Korean numbers, separated from the number by a space (K4.1, K4.4)
inline const auto kSinoCounters = std::to_array<std::u32string>({
  U"년대", U"년", U"일째", U"일", U"분기", U"분", U"초", U"원", U"층", U"호", U"회", U"세기", U"세", U"위", U"등", U"차",
  U"학년", U"주년", U"주", U"개월", U"퍼센트", U"도", U"점", U"건", U"박", U"달러", U"유로", U"엔", U"위안",
  U"파운드", U"킬로미터", U"미터", U"센티미터", U"밀리미터", U"킬로그램", U"그램", U"톤", U"리터", U"평", U"킬로",
  U"포인트", U"인분", U"승", U"패", U"월", U"타", U"실", U"쪽", U"루", U"개년"
});
// Words after a counter that keep it a counter: particles and endings (else the counter starts a word: "2시즌")
inline const auto kParticles = std::to_array<std::u32string>({
  U"은", U"는", U"이", U"가", U"을", U"를", U"에", U"의", U"도", U"만", U"과", U"와", U"로", U"으로", U"씩", U"쯤", U"께",
  U"부터", U"까지", U"동안", U"짜리", U"밖에", U"이상", U"이하", U"이내", U"미만", U"초과", U"정도", U"가량", U"간", U"당",
  U"마다", U"뿐", U"보다", U"째", U"여", U"전", U"후", U"차", U"내", U"대", U"이나", U"나", U"라", U"이라", U"였", U"이었",
  U"인", U"경", U"엔", U"이며", U"며", U"이고", U"고", U"에서", U"한테", U"된", U"하는", U"하고", U"치", U"꼴", U"다", U"이다", U"말", U"초", U"중", U"중순", U"초순", U"하순"
});
// Nouns after 번 that make it a number, not a count of times (K4.2): "3번 출구" -> "삼 번 출구"
// Particles after 번 that make it a number's name: "1번으로", "1번이"
inline const auto kNameParticles = std::to_array<std::u32string>({U"이", U"으로", U"을", U"은", U"이었", U"인", U"이며", U"이고"});
inline const auto kNumberedNouns = std::to_array<std::u32string>({
  U"출구", U"선수", U"타자", U"버스", U"게이트", U"홀", U"트랙", U"국도", U"고속도로", U"채널", U"방", U"테이블", U"문제",
  U"항목", U"조항", U"타석", U"마을버스", U"노선", U"승강장", U"플랫폼", U"좌석", U"레인", U"코스", U"후보", U"기호", U"환자", U"확진자", U"시드"
});
// Native counters read native only up to a number, Sino-Korean above it: "12개국" -> "열두 개국", "57개국" ->
// "오십칠 개국"
struct NativeLimit {
  std::u32string counter;
  int up_to;
};
inline const auto kNativeLimits = std::to_array<NativeLimit>({{U"개국", 19}, {U"경기", 19}, {U"골", 19}, {U"가구", 19}});
// Words before a hyphenated number that make it a code, digit by digit, not a range: "번호 2026-77", "#2026-77"
inline const auto kCodeCues = std::to_array<std::u32string>({U"넘버", U"번호"});
// Words after a spaced counter that keep 대 a count: "2대 이상"
inline const auto kAmounts = std::to_array<std::u32string>({U"이상", U"이하", U"미만", U"이내", U"정도", U"가량"});
// Words before a number that make 대 a count of vehicles or machines, never an age or a rank (K3.2): "자동차 3대" ->
// "자동차 세 대", "드론 50대를" -> "드론 쉰 대를", "최대 30대까지" -> "최대 서른 대까지"
inline const auto kMachineWords = std::to_array<std::u32string>({
  U"자동차", U"차", U"차량", U"승용차", U"소방차", U"구급차", U"버스", U"트럭", U"택시", U"오토바이", U"자전거",
  U"열차", U"기차", U"전동차", U"트랙터", U"굴착기", U"크레인", U"전차", U"탱크", U"비행기", U"항공기", U"여객기",
  U"전투기", U"폭격기", U"헬기", U"헬리콥터", U"드론", U"선박", U"화물선", U"함정", U"군함", U"잠수함", U"기계",
  U"장비", U"로봇", U"컴퓨터", U"노트북", U"서버", U"휴대폰", U"스마트폰", U"카메라", U"피아노", U"냉장고",
  U"세탁기", U"에어컨", U"엘리베이터", U"최대", U"최소", U"모두", U"총"
});
// Names before a regnal number (K10.3): "루이 14세" -> "루이 십사세"
inline const auto kRegnalNames = std::to_array<std::u32string>({
  U"엘리자베스", U"루이", U"프란치스코", U"헨리", U"나폴레옹", U"찰스", U"조지", U"에드워드", U"윌리엄", U"빌헬름",
  U"프리드리히", U"알렉산드르", U"니콜라이", U"표트르", U"카를", U"펠리페", U"후안", U"레오", U"요한", U"바오로",
  U"베네딕토", U"비오", U"그레고리오", U"이반", U"리처드", U"제임스", U"메리", U"빅토리아", U"구스타프", U"크리스티안",
  U"하랄", U"올라프", U"압둘라", U"살만", U"무함마드", U"마리아", U"알폰소", U"카를로스", U"필리프", U"오토", U"앙리"
});
// Days named by their date, read digit by digit (K5.6): "6·25" -> "육이오", "4.19" -> "사일구"
inline constexpr std::array<std::pair<int, int>, 9> kNamedDays = {
  {{3, 1}, {4, 3}, {4, 16}, {4, 19}, {5, 16}, {5, 18}, {6, 10}, {6, 25}, {8, 15}}
};
// Days named by their date, read as the date: "4·15", "4.15총선" -> "사월 십오 일"
inline constexpr std::array<std::pair<int, int>, 1> kDateDays = {{{4, 15}}};
// Numbers read digit by digit (K9): "112", "119"
inline constexpr std::array<int, 4> kServiceNumbers = {112, 114, 119, 128};
// Roman numerals in Latin letters, read as numbers when they stand alone (K10.3): "II" -> "이"
inline const auto kRomans = std::to_array<std::u32string>(
  {U"II", U"III", U"IV", U"VI", U"VII", U"VIII", U"IX", U"XI", U"XII"}
);
// Comparisons before a number, read after it: "<10" -> "십 미만"
inline const auto kComparisons = std::to_array<std::pair<std::u32string, std::u32string>>(
  {{U"<=", U"이하"}, {U">=", U"이상"}, {U"<", U"미만"}, {U">", U"초과"}, {U"≤", U"이하"}, {U"≥", U"이상"}}
);
// Relations between numbers, read after the second one: "10 > 5" -> "십은 오보다 크다"; = with the topic only:
// "1=1" -> "일은 일" (K8.3)
inline const auto kRelations = std::to_array<std::pair<std::u32string, std::u32string>>({
  {U"=", U""}, {U"<=", U"작거나 같다"}, {U">=", U"크거나 같다"}, {U"≤", U"작거나 같다"}, {U"≥", U"크거나 같다"},
  {U"<", U"작다"}, {U">", U"크다"}, {U"≠", U"같지 않다"}
});
// Fraction characters the normalizer leaves: "⅛" -> "팔분의 일"
struct FractionCharacter {
  char32_t character;
  int numerator;
  int denominator;
};
inline constexpr auto kFractionCharacters = std::to_array<FractionCharacter>({
  {U'⅐', 1, 7}, {U'⅑', 1, 9}, {U'⅒', 1, 10}, {U'⅕', 1, 5}, {U'⅖', 2, 5}, {U'⅗', 3, 5}, {U'⅘', 4, 5}, {U'⅙', 1, 6},
  {U'⅚', 5, 6}, {U'⅛', 1, 8}, {U'⅜', 3, 8}, {U'⅝', 5, 8}, {U'⅞', 7, 8}
});
// Video resolutions, whose p reads 피, not 포인트: "1080p" -> "천팔십 피"
inline constexpr auto kResolutions = std::to_array<int>({144, 240, 360, 480, 720, 1080, 1440, 2160, 4320});
inline const std::u32string kProgressive = U"피";
inline const std::u32string kApproximately = U"약"; // "~50", "≈ 3.14" -> "약 오십", "약 삼 점 일사"
inline const std::u32string kWith = U"과";    // After a final consonant: "칠과 삼분의 일"
inline const std::u32string kWithOpen = U"와"; // After a vowel: "사와 삼분의 이"
inline const std::u32string kTopic = U"은";    // After a final consonant: "십은 오보다 크다"
inline const std::u32string kTopicOpen = U"는"; // After a vowel: "오는 오"
inline const std::u32string kThan = U"보다"; // "십은 오보다 크다"
// Words whose number is read digit by digit (K1.3): "코로나19" -> "코로나일구"
inline const auto kDigitWords = std::to_array<std::u32string>({U"코로나", U"COVID-", U"Covid-", U"covid-"});

// Currencies written before a number (K8.4)
struct Currency {
  std::u32string symbol;
  std::u32string name;
};
inline const auto kCurrencies = std::to_array<Currency>({
  {U"US$", U"달러"}, {U"HK$", U"홍콩달러"}, {U"$", U"달러"}, {U"€", U"유로"}, {U"£", U"파운드"}, {U"¥", U"엔"},
  {U"₩", U"원"}, {U"USD", U"달러"}, {U"EUR", U"유로"}, {U"KRW", U"원"}, {U"JPY", U"엔"}
});

// Units written after a number (K10.1)
struct Unit {
  std::u32string symbol;
  std::u32string word;
  std::u32string per = U""; // Read before the number
};
inline const auto kUnits = std::to_array<Unit>({
  {U"km/h", U"킬로미터", U"시속"}, {U"m/s", U"미터", U"초속"}, {U"m/s²", U"미터 매 초 제곱"}, {U"km²", U"제곱킬로미터"}, {U"m²", U"제곱미터"},
  {U"cm²", U"제곱센티미터"}, {U"mm²", U"제곱밀리미터"}, {U"m³", U"세제곱미터"}, {U"cm³", U"세제곱센티미터"},
  {U"mm³", U"세제곱밀리미터"}, {U"ha", U"헥타르"}, {U"kg", U"킬로그램"}, {U"mg", U"밀리그램"},
  {U"g", U"그램"}, {U"km", U"킬로미터"}, {U"cm", U"센티미터"}, {U"mm", U"밀리미터"}, {U"nm", U"나노미터"},
  {U"m", U"미터"}, {U"ml", U"밀리리터"}, {U"mL", U"밀리리터"}, {U"L", U"리터"}, {U"l", U"리터"}, {U"t", U"톤"}, {U"cc", U"시시"},
  {U"kcal", U"킬로칼로리"}, {U"cal", U"칼로리"}, {U"℃", U"도"}, {U"°C", U"도"}, {U"℉", U"도", U"화씨"},
  {U"°F", U"도", U"화씨"}, {U"°", U"도"}, {U"kWh", U"킬로와트시"}, {U"kW", U"킬로와트"}, {U"MW", U"메가와트"},
  {U"GW", U"기가와트"}, {U"W", U"와트"}, {U"V", U"볼트"}, {U"mAh", U"밀리암페어시"}, {U"Hz", U"헤르츠"},
  {U"kHz", U"킬로헤르츠"}, {U"MHz", U"메가헤르츠"}, {U"GHz", U"기가헤르츠"}, {U"KB", U"킬로바이트"}, {U"kB", U"킬로바이트"},
  {U"MB", U"메가바이트"}, {U"GB", U"기가바이트"}, {U"TB", U"테라바이트"}, {U"Mbps", U"메가비피에스"},
  {U"Gbps", U"기가비피에스"}, {U"ppm", U"피피엠"}, {U"dB", U"데시벨"}, {U"ms", U"밀리초"},
  {U"%p", U"퍼센트포인트"}, {U"%P", U"퍼센트포인트"}, {U"%", U"퍼센트"}, {U"p", U"포인트"}, {U"kg·m", U"킬로그램미터"}, {U"kg∙m", U"킬로그램미터"}, {U"rpm", U"알피엠"},
  {U"μg", U"마이크로그램"}, {U"µg", U"마이크로그램"}, {U"‰", U"퍼밀"}, {U"€", U"유로"}, {U"¢", U"센트"},
  {U"K", U"켈빈"} // Only apart from its number: "273 K", but "4K"
});

inline const ::verbalis::text::Readings kSymbols = {
  {U"±", {U"플러스마이너스"}}, {U"÷", {U"나누기"}}, {U"₩", {U"원"}}, {U"%", {U"퍼센트"}}, {U"℃", {U"도"}},
  {U"²", {U"의 제곱"}}, {U"³", {U"의 세제곱"}}, {U"$", {U"달러"}}, {U"€", {U"유로"}},
  {U"№", {U"넘버"}}
};

inline const Terms kTerms = {
  .abbreviations = {{U"#", {{U"넘버", ::verbalis::text::before_number}}}},
  // The scheme read, the hyphen and www as written (K11.1): "https://www.event-us.kr" -> "https 콜론 슬래시 슬래시 www
  // 점 event-us 점 kr"
  .web = {.dot = U"점", .at = U"골뱅이", .slash = U"슬래시", .hyphen = U"", .underscore = U"언더바",
          .backslash = U"백슬래시", .colon = U"콜론", .tilde = U"물결표", .digits = {U"공", U"일", U"이", U"삼", U"사", U"오", U"육", U"칠", U"팔", U"구"},
          .cut = true, .www = U"www", .numbers = true, .scheme = true},
  .closing = {}
};

} // namespace verbalis::languages::ko
