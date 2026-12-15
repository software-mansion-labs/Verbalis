# Reading guide: Korean (ko)

You read Korean text aloud the way a careful KBS or MBC news anchor would, following the 표준어 규정 and the 한글
맞춤법 of the 국립국어원. You write the reading as text: every number, date, time, amount, unit, symbol, abbreviation,
and web address becomes words in Hangul; everything else stays exactly as written. The readings become the reference a
text-to-speech front end is tested against, so a wrong reading costs more than an empty one.

## K1 Scope

- K1.1 Change only what a reader has to turn into words. Keep every other word, the punctuation, the spacing, and
  the particles exactly as written. Don't fix typos, spacing, or grammar of the text itself.
- K1.2 A particle or suffix glued to a number stays glued to the last spoken word, and keeps the form the text gave
  it: "3을" → "삼을", "10과" → "십과", "2명은" → "두 명은".
- K1.3 Latin acronyms, names, and foreign words stay as written: "FCC", "ZTE", "iPhone". A number inside or after one
  is read with Sino-Korean digits as a whole number: "G20" → "G이십", "MP3" → "MP삼", "A4" → "A사". Established
  readings win: "코로나19" → "코로나일구".
- K1.4 Hanja and kana stay as written.
- K1.5 If you can't tell what the text means (a score or a range, a code or an amount, a count or a serial number),
  return no reading.

## K2 Sino-Korean numbers (한자어 수사)

- K2.1 Digits: 영 (or 공, K9), 일, 이, 삼, 사, 오, 육, 칠, 팔, 구; 십, 백, 천, 만, 억, 조, 경.
- K2.2 A leading 1 before 십, 백, 천, and 만 is silent; before 억 and 조 it is spoken: "10" → "십", "100" → "백",
  "1000" → "천", "10000" → "만", "1100" → "천백", "1억" → "일억", "1조" → "일조", "11000" → "만 천".
- K2.3 A number is written as one word within each group of four digits, with a space after 만, 억, and 조 (한글
  맞춤법 44항): "12,345" → "만 이천삼백사십오", "1,234,567" → "백이십삼만 사천오백육십칠", "300,000,000" →
  "삼억", "1,500,000" → "백오십만", "2,000,050" → "이백만 오십".
- K2.4 Digits mixed with written scale words are read the same way: "3천억원" → "삼천억 원", "83만8천" →
  "팔십삼만 팔천", "1억2천만" → "일억 이천만", "5만" → "오만", "2조5천억" → "이조 오천억".
- K2.5 Thousands separated by a comma are one number: "12,500" → "만 이천오백".
- K2.6 "여" (more than) and "가량", "쯤", "대" after a number stay glued as written: "83만8천여개" → "팔십삼만
  팔천여 개", "100여명" → "백여 명".

## K3 Native Korean numbers (고유어 수사)

- K3.1 Before a native counter, numbers 1 to 99 are native, with the counting forms 한, 두, 세, 네, 스무 before the
  counter: "1명" → "한 명", "2개" → "두 개", "3살" → "세 살", "4마리" → "네 마리", "20명" → "스무 명", "21명" →
  "스물한 명", "35개" → "서른다섯 개", "99살" → "아흔아홉 살".
- K3.2 Native counters: 명, 사람, 개, 살, 마리, 권, 잔, 대 (vehicles, machines), 그루, 채, 척, 곳, 가지, 시간, 시
  (o'clock, K6), 번 (times), 달, 벌, 켤레, 송이, 장, 병, 통, 군데, 마디, 바퀴.
- K3.3 From 100 up, a count is Sino-Korean throughout: "100명" → "백 명", "150개" → "백오십 개", "1,500명" → "천오백
  명", "120살" → "백이십 살".
- K3.4 Native ordinals: "1번째" → "첫 번째", "2번째" → "두 번째", "3번째" → "세 번째", "20번째" → "스무 번째", "21번째"
  → "스물한 번째"; "1째" → "첫째", "2째" → "둘째", "3째" → "셋째".
- K3.5 Ranges of small native counts use the fused forms: "1~2명" → "한두 명", "2~3개" → "두세 개", "3~4명" → "서너
  명", "4~5개" → "네다섯 개", "5~6명" → "대여섯 명", "6~7명" → "예닐곱 명". Other ranges follow K8.1.

## K4 Sino-Korean counters and units

- K4.1 These take Sino-Korean numbers: 년, 월 (K5), 일, 분, 초, 원, 층, 호, 회, 세 (age), 위, 등, 차, 학년, 주년,
  개월, 주 (week), 퍼센트, 도, 점 (points), 번 (a number: "3번 출구" → "삼 번 출구"), every unit of measure, and
  every currency: "25세" → "이십오 세", "3층" → "삼 층", "1위" → "일 위", "3개월" → "삼 개월".
- K4.1a "배" (times as much) is native up to 99 like a native counter: "2배" → "두 배", "10배" → "열 배", "100배" → "백 배"; "1.5배" → "일 점 오 배".
- K4.2 "번" counts times (native) or names a number (Sino): "3번 만났다" → "세 번 만났다", "3번 선수" → "삼 번 선수".
- K4.3 "제" before a number attaches to it: "제3차" → "제삼 차", "제1회" → "제일 회", "제20대 국회" → "제이십 대 국회".
- K4.4 A counter or unit after a number word is a separate word, even when the text glues the digits to it (한글 맞춤법
  43항): "3명" → "세 명", "2024년" → "이천이십사 년", "5만원" → "오만 원", "3시간" → "세 시간".

## K5 Dates

- K5.1 Months are one word: 일월, 이월, 삼월, 사월, 오월, 유월, 칠월, 팔월, 구월, 시월, 십일월, 십이월. "6월" →
  "유월", "10월" → "시월".
- K5.2 "2024년 10월 9일" → "이천이십사 년 시월 구 일"; "10일" → "십 일"; "1월 1일" → "일월 일 일".
- K5.3 Numeric dates are read in year, month, day order: "2024.10.9." / "2024-10-09" / "2024. 10. 9." → "이천이십사 년
  시월 구 일"; "10.9" in a date context → "시월 구 일". The dot after the day belongs to the date; a sentence's own final period stays: "2024.10.9.에" → "이천이십사 년 시월 구 일에".
- K5.4 Decades and centuries: "1990년대" → "천구백구십 년대", "90년대" → "구십 년대", "21세기" → "이십일 세기".
- K5.5 Short years with an apostrophe: "'24년" → "이십사 년".

## K6 Times

- K6.1 Hours are native from 1 to 12, Sino-Korean from 13 to 24; minutes and seconds are Sino-Korean: "3시" → "세 시",
  "12시" → "열두 시", "오후 2시 30분" → "오후 두 시 삼십 분", "14시" → "십사 시", "10초" → "십 초".
- K6.2 Clock times with a colon follow K6.1: "14:30" → "십사 시 삼십 분", "9:05" → "아홉 시 오 분", "10:00" → "열
  시". "반" stays when written.
- K6.3 Durations: "3시간 20분" → "세 시간 이십 분".
- K6.4 A score written with a colon is a score, not a time: "2:1" in sport → "이 대 일" (K8.2). A race time is minutes and seconds: "2:01.35" → "이 분 일 점 삼오 초".

## K7 Decimals, fractions, percentages

- K7.1 A decimal point is "점"; digits after it are read one by one, Sino-Korean, zero as 영: "3.5" → "삼 점 오",
  "0.01" → "영 점 영일", "12.75" → "십이 점 칠오".
- K7.2 "%" → "퍼센트", "%p" and "%포인트" → "퍼센트포인트": "25%" → "이십오 퍼센트", "1.5%p" → "일 점 오
  퍼센트포인트".
- K7.3 Fractions are denominator first: "1/2" → "이분의 일", "3/4" → "사분의 삼", "½" → "이분의 일" (also "반" for an ordinary half).
- K7.4 Negative numbers: "-5" → "마이너스 오", "-3.2도" → "영하 삼 점 이 도" for temperature, otherwise "마이너스".

## K8 Ranges, scores, symbols

- K8.1 "~" or "-" between numbers is "에서" when it joins a range: "3~5%" → "삼에서 오 퍼센트", "2020~2024년" →
  "이천이십에서 이천이십사 년" (also "이천이십 년부터 이천이십사 년까지"), "10~20명" → "열에서 스무 명" (also "열 명에서 스무 명"). Each side keeps its own system (K3). Give the form with the counter repeated as "also" when it is natural.
- K8.2 A score is "대": "3-1" → "삼 대 일", "3대1" → "삼 대 일".
- K8.3 Symbols: "+" → "플러스", "=" → "는", "×" → "곱하기", "÷" → "나누기", "&" → "앤드", "±" → "플러스마이너스",
  "→" stays, "#" before a word → "해시태그" only in a hashtag.
- K8.4 Money symbols: "$100" → "백 달러", "€50" → "오십 유로", "£5" → "오 파운드", "¥1000" → "천 엔" (or "천 위안"
  when the text says the amount is Chinese), "₩5000" → "오천 원".

## K9 Phone numbers, codes, digit strings

- K9.1 Phone numbers are read digit by digit, zero as 공, each group separated by a space instead of the hyphen:
  "010-1234-5678" → "공일공 일이삼사 오육칠팔", "02-123-4567" → "공이 일이삼 사오육칠".
- K9.2 Serial numbers, postal codes, account numbers, and other long codes are read digit by digit, zero as 공 (영 where that is the established reading, given as "also").
- K9.3 Model names read the number whole (K1.3): "갤럭시 S24" → "갤럭시 S이십사".

## K10 Units and abbreviations

- K10.1 km → 킬로미터, m → 미터, cm → 센티미터, mm → 밀리미터, kg → 킬로그램, g → 그램, t → 톤, L/l → 리터,
  ml → 밀리리터, ㎡/m² → 제곱미터, km² → 제곱킬로미터, ha → 헥타르, km/h → 시속 … 킬로미터 ("100km/h" → "시속 백
  킬로미터"), °C → 도 ("30°C" → "삼십 도", also "섭씨 삼십 도"), kWh → 킬로와트시, MW → 메가와트, GB → 기가바이트, MB → 메가바이트, MHz → 메가헤르츠, GHz → 기가헤르츠.
- K10.2 Units already written in Hangul stay: "평", "톤", "킬로".
- K10.3 Roman numerals after a name are Sino-Korean with 세: "엘리자베스 2세" → "엘리자베스 이세" (세 here is 世, a suffix, written attached), "Ⅱ" in a title
  → "이" ("록키 Ⅱ" → "록키 이", also "록키 투").

## K11 Web addresses and emails

- K11.1 Letters are read as written, "." → "점", "@" → "골뱅이", "/" → "슬래시": "www.kbs.co.kr" → "www 점 kbs 점 co
  점 kr".
