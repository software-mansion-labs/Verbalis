#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_ko_test) {
  // Sino-Korean by groups of four digits, a space after 만 and 억; a 1 before 십, 백, 천, 만 is silent
  ASSERT_EQUALS(U"백이십삼만 사천오백육십칠, 만 이천오백, 삼억, 이백만 오십, 천백, 만 천, 일억",
                verbalize("ko", U"1,234,567, 12,500, 300,000,000, 2,000,050, 1100, 11000, 100000000"));
  // Scale words written after digits
  ASSERT_EQUALS(U"삼천억 원, 팔십삼만 팔천여 개, 일억 이천만 원, 이조 오천억 원, 만 원, 일 점 오억",
                verbalize("ko", U"3천억원, 83만8천여개, 1억2천만원, 2조5천억원, 1만원, 1.5억"));
  // Native numbers before native counters, up to 99; Sino-Korean from 100 and before Sino-Korean counters
  ASSERT_EQUALS(U"한 명, 두 개, 세 살, 스무 명, 스물한 명, 아흔아홉 살, 백 명, 백오십 개, 이십오 세, 삼 층, 두 배",
                verbalize("ko", U"1명, 2개, 3살, 20명, 21명, 99살, 100명, 150개, 25세, 3층, 2배"));
  // 번 counts times or names a number; ordinals; 제; 20대 counts ages; a counter starting a word is no counter
  ASSERT_EQUALS(U"세 번 만났다, 삼 번 출구, 첫 번째, 두 번째, 셋째, 제삼 차, 제이십 대 국회, 이십 대 여성, 이시즌",
                verbalize("ko", U"3번 만났다, 3번 출구, 1번째, 2번째, 3째, 제3차, 제20대 국회, 20대 여성, 2시즌"));
  // Dates: months as one word, numeric dates, days named by their date
  ASSERT_EQUALS(
      U"이천이십사 년 시월 구 일, 이천이십삼 년 유월 육 일에, 이천이십사 년 일월 일 일, 일월 일 일, 육이오 전쟁, "
      U"천구백구십 년대, 이십일 세기",
      verbalize("ko", U"2024년 10월 9일, 2023.6.6.에, 2024-01-01, 1월1일, 6·25 전쟁, 1990년대, 21세기"));
  // Times: hours native up to 12, then Sino-Korean; a range; a race time
  ASSERT_EQUALS(
      U"오후 두 시 삼십 분, 십사 시 삼십 분, 아홉 시 오 분, 열 시, 아홉 시 삼십 분에서 십팔 시, 스물네 시간, 이 분 "
      U"일 점 삼오 초",
      verbalize("ko", U"오후 2시 30분, 14:30, 9:05, 10:00, 09:30~18:00, 24시간, 2:01.35"));
  // Decimals, percentages, fractions, signs
  ASSERT_EQUALS(U"삼 점 오, 영 점 영일 퍼센트, 일 점 오 퍼센트포인트, 이분의 일, 마이너스 오, 영하 삼 점 이 도",
                verbalize("ko", U"3.5, 0.01%, 1.5%p, 1/2, -5, -3.2도"));
  // Ranges and scores
  ASSERT_EQUALS(
      U"삼에서 오 퍼센트, 두세 개, 열에서 스무 명, 구월에서 시월, 서너 시, 세에서 다섯 시, 삼 대 일로 이겼다, 삼 대 일",
      verbalize("ko", U"3~5%, 2~3개, 10~20명, 9~10월, 3~4시, 3~5시, 3-1로 이겼다, 3대1"));
  // Money, units, phone numbers, codes, regnal numbers
  ASSERT_EQUALS(
      U"백 달러, 오천 원, 삼십오억 달러, 시속 백 킬로미터, 이 점 오 기가바이트, 공일공 일이삼사 오육칠팔, 공이 일이삼 "
      U"사오육칠, G이십, 코로나일구, 엘리자베스 이세",
      verbalize("ko",
                U"$100, ₩5000, $3.5 billion, 100km/h, 2.5GB, 010-1234-5678, (02)123-4567, G20, 코로나19, "
                U"엘리자베스 2세"));
  // 대 counts cars before a particle, names a rank or an age otherwise; 번 names a number before 으로 or a mark;
  // some counters are native only up to 19; 여 reads Sino-Korean
  ASSERT_EQUALS(
      U"세 대가, 두 대 이상, 오 대 대통령, 일 번으로, 다섯 번이나, 열두 개국, 오십칠 개국, 세 경기, 이십여 대, "
      U"삼십여 명",
      verbalize("ko", U"3대가, 2대 이상, 5대 대통령, 1번으로, 5번이나, 12개국, 57개국, 3경기, 20여대, 30여 명"));
  // Days with a middle dot digit by digit up to September, as two numbers from October; service numbers digit by digit
  ASSERT_EQUALS(
      U"사일구와 오일팔 민주묘지, 육이오, 팔일오, 십이·십이, 사월 십오 일, 사 점 삼 퍼센트, 일일이에, 코로나 일구",
      verbalize("ko", U"4.19와 5.18 민주묘지, 6·25, 8·15, 12·12, 4·15, 4.3%, 112에, 코로나 19"));
  // Ranges: after a counter, below zero, seasons; + between words; groups of thousands with spaces
  ASSERT_EQUALS(U"십일월에서 십이월, 영하 오에서 사 도, 이천십오에서 십육시즌, 서너 시, 출루율 플러스 장타율, 백만",
                verbalize("ko", U"11월~12월, -5~4도, 2015-16시즌, 3~4시, 출루율+장타율, 1 000 000"));
  // 개 before a noun; mixed numbers; ~ between words; lots, local numbers, and long codes; Roman numerals; comparisons
  ASSERT_EQUALS(
      U"다섯 개광역시, 육십오 개소, 세 끼, 팔팔 년생, 사와 삼분의 이이닝, 서울에서 부산, D 마이너스 일, 뉴스원, 이, "
      U"십 미만, 리터당, 백칠십삼의 칠, 육공일이 육삼칠삼, S&P, 김앤드정, 일공사칠이일사팔육",
      verbalize("ko",
                U"5개광역시, 65개소, 3끼, 88년생, 4⅔이닝, 서울~부산, D-1, 뉴스1, II, <10, ℓ당, 173-7, 6012-6373, "
                U"S&P, 김&정, 104721486"));
  // Versions after v, signs before money and points, trillions, spaced phone numbers, resolutions
  ASSERT_EQUALS(
      U"v일 점 이 점 삼, 마이너스 오천 원, 마이너스 오십 달러, 마이너스 영 점 오, 일조 이천억 달러, 공일공 일이삼사 "
      U"오육칠팔, 플러스 팔이 일공 일이삼사 오육칠팔, 천팔십 피, 삼 점 오 포인트",
      verbalize("ko", U"v1.2.3, -₩5,000, -$50, -.5, $1.2T, 010 1234 5678, +82 10 1234 5678, 1080p, 3.5p"));
  // Comparisons, relations, about, fractions before units, race times with a comma
  ASSERT_EQUALS(
      U"오 미만, 십 이상, 십은 오보다 크다, 이 플러스 이는 사, 일은 일, 약 오십, 약 삼 점 일사, 이분의 일 "
      U"킬로그램, 이 분 구 점 영이 초",
      verbalize("ko", U"< 5, >= 10, 10 > 5, 2 + 2 = 4, 1=1, ~50, ≈ 3.14, 1/2kg, 2:09,02"));
  // Ranges below zero on both sides, with the unit or symbol repeated, and after 시
  ASSERT_EQUALS(U"영하 십에서 영하 오 도, 오십 퍼센트에서 칠십 퍼센트, 십에서 이십 달러, 아홉 시에서 십팔 시",
                verbalize("ko", U"-10~-5도, 50%–70%, $10-$20, 9시-18시"));
  // Rates, squares and cubes, durations, more units, fraction characters, exponents, dimensions, midnight
  ASSERT_EQUALS(
      U"제곱미터당 십 유로, 초당 백 메가바이트, 구 점 팔 미터 매 초 제곱, 백 세제곱센티미터, 백 제곱밀리미터, 두 시간 "
      U"삼십 분, 한 시간 오 분 십 초, 백 킬로바이트, 이백칠십삼 켈빈, 사K, 오 퍼밀, 팔분의 일, 일 점 오 곱하기 십의 "
      U"마이너스 삼 승, 천구백이십 곱하기 천팔십, 영 시 영 분 영 초, 영 시",
      verbalize("ko",
                U"10 €/m², 100 MB/s, 9.8 m/s², 100cm³, 100mm², 2h 30m, 1h 5m 10s, 100 kB, 273 K, 4K, 5‰, ⅛, "
                U"1.5e-3, 1920x1080, 00:00:00, 00:00"));
  // A month and a day that exist; 2월 30일 isn't a date
  ASSERT_EQUALS(U"이천이십사 년 이월 이십구 일, 이천이십사-이-삼십", verbalize("ko", U"2024.2.29, 2024-02-30"));
  // An equation: the - is a subtraction, not a range; = is 는
  ASSERT_EQUALS(U"오 퍼센트 빼기 삼 퍼센트는 이 퍼센트, 오 빼기 삼은 이, 오십 퍼센트에서 칠십 퍼센트",
                verbalize("ko", U"5% - 3% = 2%, 5 - 3 = 2, 50 % - 70 %"));
  // 대 counts vehicles and machines after their noun, also apart from its number; glued after a multiple of ten, an age
  ASSERT_EQUALS(U"자동차 세 대, 차 세 대. 기계 다섯 대, 버스 두 대가, 드론 쉰 대를, 스무 대만, 이십 대 여성, 삼 대 일",
                verbalize("ko", U"자동차 3대, 차 3대. 기계 5대, 버스 2대가, 드론 50대를, 20 대만, 20대 여성, 3대1"));
  // # before a word in a hashtag; not after a word
  ASSERT_EQUALS(U"해시태그여행 사진, C# 언어", verbalize("ko", U"#여행 사진, C# 언어"));
  // Up to 경 by groups; past them a scale stays as written, never dropped
  ASSERT_EQUALS(U"구천구백구십구경 구천구백구십구조 원, 만경, 십억 달러T, 오천억 달러",
                verbalize("ko", U"9999경9999조원, 10000경, $1000000000T, $0.5T"));
  // Nothing is over zero: 1/0 stays as written
  ASSERT_EQUALS(U"일/영, 이분의 일", verbalize("ko", U"1/0, 1/2"));
  return true;
}

// A hyphenated number after a number word is a code, digit by digit; a span of years stays a range
REGISTER_TEST(numbers_ko_code_test) {
  ASSERT_EQUALS(U"넘버 이공이육 칠칠, 번호 이공이육 칠칠", verbalize("ko", U"#2026-77, 번호 2026-77"));
  ASSERT_EQUALS(U"이천십오에서 십육 시즌", verbalize("ko", U"2015-16 시즌"));
  return true;
}

// A comparison and an equation before a particle, a duration before 분, and a code before a particle
REGISTER_TEST(numbers_ko_reverb_pass_test) {
  ASSERT_EQUALS(U"x 오 초과이면 끝난다. 나이 십팔 이상인 사람.",
                verbalize("ko", U"x > 5이면 끝난다. 나이 ≥ 18인 사람."));
  ASSERT_EQUALS(U"이 플러스 이는 사라는 건 안다.", verbalize("ko", U"2+2=4라는 건 안다."));
  ASSERT_EQUALS(U"영상 길이는 사십팔 분 십이 초이다.", verbalize("ko", U"영상 길이는 48:12분이다."));
  ASSERT_EQUALS(U"운송장 번호 이공이육 일일팔 사사공구로 조회한다.",
                verbalize("ko", U"운송장 번호 2026-118-4409로 조회한다."));
  return true;
}

} // namespace verbalis::test
