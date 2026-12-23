enum class Signal {none,aim,cell,critical,draw,empty,enter,exhausted,exit,hit,hurt,kill,reload,scope,shot,sprint,stim};
enum class When {none,aimed,any,bare,battle,big,bot,burst,chain,compact,cross,distance,dosed,dry,exotic,first,fresh,full,gamble,head,hip,low,melee,moving,panic,person,rad,repeat,revenge,safe,scoped,shell,swap,tactical,tired,twice,wounded};
enum class Pay {none,ammo,ap,caps,guard,hp,limb,power,rate,regen,reload,scrap,slow,speed};
struct Rule{Signal event;When test;Pay pay;};
inline constexpr Rule rules[121]={{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},
 {Signal::hit,When::swap,Pay::speed}, // 21 도장깨기
 {Signal::hit,When::head,Pay::reload}, // 22 치과보험
 {Signal::hit,When::shell,Pay::ap}, // 23 산탄연금
 {Signal::hit,When::burst,Pay::power}, // 24 콩알세례
 {Signal::hit,When::repeat,Pay::rate}, // 25 외과과실
 {Signal::empty,When::any,Pay::speed}, // 26 탄피서핑
 {Signal::reload,When::dry,Pay::power}, // 27 무료체험
 {Signal::reload,When::tactical,Pay::ap}, // 28 선납세금
 {Signal::hit,When::melee,Pay::regen}, // 29 주먹도장
 {Signal::hit,When::aimed,Pay::guard}, // 30 조준세
 {Signal::kill,When::hip,Pay::rate}, // 31 허리디스크
 {Signal::kill,When::scoped,Pay::ap}, // 32 매의퇴근
 {Signal::hit,When::revenge,Pay::power}, // 33 악성민원
 {Signal::kill,When::chain,Pay::slow}, // 34 두번째부고
 {Signal::hit,When::low,Pay::reload}, // 35 납품기한
 {Signal::hit,When::cross,Pay::guard}, // 36 총검면접
 {Signal::hit,When::exotic,Pay::ap}, // 37 불량배터리
 {Signal::hit,When::bot,Pay::power}, // 38 철거허가
 {Signal::kill,When::person,Pay::speed}, // 39 해고통지
 {Signal::aim,When::full,Pay::rate}, // 40 면허갱신
 {Signal::scope,When::fresh,Pay::power}, // 41 심호흡
 {Signal::shot,When::panic,Pay::reload}, // 42 묻지마
 {Signal::hit,When::moving,Pay::slow}, // 43 총알택시
 {Signal::draw,When::battle,Pay::reload}, // 44 파업종료
 {Signal::kill,When::melee,Pay::rate}, // 45 퇴직금
 {Signal::hit,When::big,Pay::ammo}, // 46 복사기
 {Signal::aim,When::compact,Pay::power}, // 47 결투신청
 {Signal::hit,When::first,Pay::rate}, // 48 살인예고
 {Signal::hurt,When::panic,Pay::hp}, // 49 보험사기
 {Signal::hurt,When::twice,Pay::guard}, // 50 단체할인
 {Signal::critical,When::any,Pay::ap}, // 51 임종면담
 {Signal::exit,When::wounded,Pay::hp}, // 52 병가신청
 {Signal::exhausted,When::battle,Pay::guard}, // 53 비상계단
 {Signal::hurt,When::rad,Pay::regen}, // 54 방사능찜질
 {Signal::sprint,When::distance,Pay::guard}, // 55 철인삼종
 {Signal::kill,When::tired,Pay::ap}, // 56 야근수당
 {Signal::stim,When::any,Pay::speed}, // 57 주삿바늘
 {Signal::stim,When::wounded,Pay::limb}, // 58 재활센터
 {Signal::kill,When::bot,Pay::limb}, // 59 장기기증
 {Signal::hit,When::panic,Pay::hp}, // 60 생명줄
 {Signal::hurt,When::scoped,Pay::slow}, // 61 눈먼총알
 {Signal::hurt,When::bare,Pay::ap}, // 62 빈손우대
 {Signal::enter,When::wounded,Pay::guard}, // 63 위험수당
 {Signal::exhausted,When::safe,Pay::hp}, // 64 불법주차
 {Signal::reload,When::revenge,Pay::guard}, // 65 납차폐
 {Signal::exit,When::rad,Pay::limb}, // 66 퇴원수속
 {Signal::kill,When::panic,Pay::slow}, // 67 유언취소
 {Signal::critical,When::rad,Pay::hp}, // 68 비상식량
 {Signal::kill,When::exotic,Pay::caps}, // 69 중고나라
 {Signal::kill,When::bot,Pay::caps}, // 70 로봇연금
 {Signal::kill,When::melee,Pay::scrap}, // 71 철물점
 {Signal::kill,When::chain,Pay::caps}, // 72 장례공제
 {Signal::kill,When::head,Pay::scrap}, // 73 우표수집
 {Signal::kill,When::shell,Pay::ammo}, // 74 자판기
 {Signal::kill,When::big,Pay::ammo}, // 75 밀수업자
 {Signal::kill,When::dosed,Pay::caps}, // 76 약값청구
 {Signal::cell,When::safe,Pay::speed}, // 77 세관신고
 {Signal::sprint,When::safe,Pay::regen}, // 78 배달완료
 {Signal::cell,When::bare,Pay::ap}, // 79 관광안내
 {Signal::exit,When::any,Pay::speed}, // 80 청소당번
 {Signal::exit,When::tired,Pay::ap}, // 81 야전정비
 {Signal::sprint,When::distance,Pay::ap}, // 82 후불교통
 {Signal::kill,When::compact,Pay::caps}, // 83 잔돈교환
 {Signal::kill,When::rad,Pay::scrap}, // 84 고철수집
 {Signal::kill,When::scoped,Pay::ammo}, // 85 회수명령
 {Signal::kill,When::revenge,Pay::caps}, // 86 전쟁채권
 {Signal::enter,When::fresh,Pay::speed}, // 87 영업재개
 {Signal::stim,When::tired,Pay::ap}, // 88 응급배송
 {Signal::hit,When::head,Pay::slow}, // 89 사채업자
 {Signal::hit,When::melee,Pay::hp}, // 90 흡혈면허
 {Signal::aim,When::any,Pay::power}, // 91 유리대포
 {Signal::hit,When::repeat,Pay::rate}, // 92 고정포대
 {Signal::reload,When::dry,Pay::slow}, // 93 황금손가락
 {Signal::hit,When::rad,Pay::guard}, // 94 방사능신도
 {Signal::stim,When::any,Pay::rate}, // 95 의료과실
 {Signal::kill,When::bot,Pay::scrap}, // 96 캔따개
 {Signal::kill,When::gamble,Pay::caps}, // 97 파산신청
 {Signal::hit,When::low,Pay::ammo}, // 98 탄약성애자
 {Signal::hurt,When::any,Pay::power}, // 99 산재왕
 {Signal::enter,When::bare,Pay::guard}, // 100 결근의달인
 {Signal::none,When::none,Pay::slow},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::rate},
 {Signal::none,When::none,Pay::reload},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::guard},
 {Signal::none,When::none,Pay::power},
 {Signal::none,When::none,Pay::slow},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::slow},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::none},
 {Signal::none,When::none,Pay::guard},
 {Signal::none,When::none,Pay::speed},
 {Signal::none,When::none,Pay::power},
 {Signal::none,When::none,Pay::speed},
 {Signal::none,When::none,Pay::rate},
 {Signal::none,When::none,Pay::slow},
};
inline constexpr const wchar_t* prices[]={L"재장전 속도 -30%",L"AP 전량 소모, 최대 50% 회복",L"총기 피해 -30%",L"이동 속도 -25%",L"받는 피해 +30%",L"AP 최대치의 25% 지불",L"최대 AP의 40% 소모",L"받는 피해 +45%",L"공격 속도 -20%",L"방사능 조건과 이동 -20%",L"총기 피해 -45%",L"재장전 -25%",L"최대 AP 20% 지불",L"총기 피해 -20%",L"받는 피해 +25%",L"피격 시 정산 취소, 전투 중 1킬 필요",L"재장전 -35%",L"공격 속도 -25%",L"최대 AP 30% 지불",L"받는 피해 +35%"};
