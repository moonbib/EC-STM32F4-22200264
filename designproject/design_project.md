# Jedi Simulator: Lightsaber and Force Sensing System

Date: TBD  
Author / Partner: TBD  
GitHub Repository: TBD  
Demo Video: TBD

## I. Introduction

### Overview

Jedi Simulator는 STM32F411 보드 두 대로 구성하는 비접촉 체험 시스템이다. 사용자는 색상 물체를 Kyber Crystal로 선택해 광선검의 발광색을 정한다. MCU1은 광선검의 빛·진동·음향과 손잡이 입력을 제어한다. 사용자가 착용하는 MCU2는 안경 정면의 물체까지 거리를 측정하고, 물체가 설정 거리 안으로 들어오면 표시 LED와 착용형 진동모터로 알린다. MCU1은 알림 이후 MPU6050 자이로스코프로 사용자의 반응을 판정한다. 초음파로 관측하는 값은 반사 물체까지의 거리이며, 사람과 일반 물체 모두 감지 대상이다. 시연은 물리적인 타격 없이 진행한다.

> **그림 01 · 갱신 필요.** 이전 개념도는 PC의 가상 상대를 중심으로 그렸다. 새 개념도에는 안경 센서와 두 진동모터의 위치·역할을 표시해야 한다.

![Rev. 0.2 프로젝트 개념도](../report/img/01_project_overview.png)

| 표기 | 의미 |
|---|---|
| 확정 설계 | 이번 설계에서 채택한 역할, 동작 또는 기구 설계 기준 |
| 초기안 | 구현과 시험에서 조정할 제어 방식, 인터페이스 및 배치 후보 |
| 실측 필요 | 보유 부품의 치수·전기 특성 또는 조립 후 성능으로 확인할 항목 |
| TBD | 부품 선정, 수치, 실행 정책 또는 시험 결과가 미정인 항목 |

### Requirements

| 항목 | 충족 계획 | 상태 |
|---|---|---|
| MCU 2개 | MCU1은 Lightsaber Controller, MCU2는 착용형 Force Sensing Controller | 역할 확정 · 구현 예정 |
| 센서 최소 3개 | FSR402, MPU6050, 컬러센서, 초음파 거리 센서 | 충족 예정 |
| 아날로그 센서 최소 1개 | FSR402 분압을 ADC로 읽어 파지 상태 측정 | 충족 예정 |
| 디지털 센서 최소 1개 | MPU6050의 3축 각속도를 I²C로 읽음 | 충족 예정 |
| 액추에이터 최소 2개 | 칼날 LED 스트립, 손잡이 진동모터, 스피커, 감지 표시 LED, 착용형 진동모터 | 충족 예정 |
| 무선 통신 최소 1개 | MCU1·MCU2가 Bluetooth로 Mode와 이벤트 공유 | 방식 확정 · 모듈 및 연결 구성 TBD |
| Timer Interrupt IRQ 최소 1개 | 주기 작업 예약에 타이머 인터럽트 활용 검토 | 충족 예정 · 타이머, 주기, 우선순위 TBD |
| System Mode 최소 3개 | 두 MCU가 OFF, READY, PLAY, SENSE와 동일한 Mode ID를 사용 | 4개 Mode 확정 · 구현 예정 |

강의 양식의 요구사항과 프로젝트 입력 조건을 함께 반영했다. [EC Design Project](https://ykkimhgu.github.io/EC-STM32F4-Book/chapters/ch18-project/01-design-project.html)

#### Hardware

| 부품 | 모델 | 수량 | 인터페이스 / 주요 규격 | 역할과 선정 이유 |
|---|---|---:|---|---|
| MCU | STM32F411 / NUCLEO-F411RE 기준 | 2 | ADC, I²C, USART, TIM, DMA | 광선검 제어와 착용형 감지를 각 보드에서 수행 |
| 압력 센서 | FSR 402 | 1 | 저항식 2선, 분압 → ADC | 얇고 유연하여 평평한 파지면에 부착 가능. 활성부와 테일 규격 실측 |
| IMU | MPU6050 | 1 | I²C, 3축 가속도 + 3축 각속도 | 자이로스코프로 손잡이의 3축 각속도를 측정. 브레이크아웃 규격 TBD |
| 컬러센서 | TCS34725 / Keyestudio KS0407 또는 TCS3200 / Keyestudio | 1 | 전자는 I²C RGBC, 후자는 채널 선택 및 주파수 출력 | MCU2에서 Kyber Crystal 색 측정. 실제 구매 모델과 기판 표기 확인 후 배선 결정 |
| 초음파 거리 센서 | HC-SR04 후보 | 1 | TRIG / ECHO, 전원·신호 레벨 확인 | 안경 정면의 물체까지 거리 측정 |
| 손잡이 진동모터 | PN-VM102 | 1 | 코인형 Ø10 × 2 mm, 공급 자료 기준 DC 3 V, 약 60 mA | MCU1의 촉각 출력. 기동 전류·진동 특성 실측 |
| 손잡이 모터 드라이버 | DRV8833 | 1 | PWM 입력, H-브리지, IC의 VM 범위 2.7–10.8 V | PN-VM102 정격에 맞춰 구동 |
| 착용형 진동모터 | 모델 TBD | 1 | 정격·기동 전류·PWM duty 실측 필요 | MCU2의 SENSE 진입 알림 |
| 착용형 모터 드라이버 | DRV8833 후보 | 1 | MCU2 제어 출력, 모터용 전원 | 착용형 모터 구동. 모터 정격에 맞춰 선정 |
| Detection Indicator LED | NUCLEO 내장 LED 또는 외부 LED | 1 | GPIO, 세부 핀 TBD | MCU2가 물체를 감지한 직후 점등 |
| 버튼 | 기존 BOM 기준 모델 TBD | 1 | 접점 입력, GPIO/EXTI 후보 | MCU1의 시스템 활성화·종료 입력 |
| LED 스트립 | SMG SY-LD036 | 1 | WS2812 호환, 5 V, 144 LED/m, 1 m | MCU1의 칼날 발광·점화 연출. 실물의 폭·절단 피치·소비전류 확인 |
| MP3 모듈 | DFPlayer Mini / DFR0299 | 1 | UART, MicroSD, SPK1/SPK2 | 손잡이 내부에서 상태에 맞는 단일 음원 재생 |
| 스피커 | SparkFun COM-21311 | 1 | 4 Ω, 2.5 W, Ø28 mm, 두께 약 4 mm 초과 | 손잡이 하단 출력. SPK1/SPK2 직결로 MCU 핀 배정 불필요. 커넥터 포함 높이 실측 |
| Bluetooth 모듈 | 보유 모듈 모델·역할 확인 | TBD | UART 후보, 직접 연결 또는 PC 중계 TBD | 두 MCU의 Mode·색상·감지·결과 교환 |
| 착용형 전원 | 모델 TBD | TBD | 공급 레일, 용량 및 사용 시간 TBD | MCU2와 안경 센서·LED·착용형 모터에 전원 공급 |
| 안경 / 센서 마운트 | 모델 및 고정 방식 TBD | 1 | 센서 방향과 시야, 배선 여유 실측 | 초음파 송수신부를 전방에 고정 |
| 광선검 조립·전원 | 튜브, 확산재, 배선 및 전원 | TBD | 소재, 커넥터, 전원 정격 TBD | 스트립·모터·오디오 부하 공급과 내부 고정 |

기존 준비물 표(`임베 준비물.xlsx`, Sheet 1–4)와 구매 부품의 대조는 보류 중이다. KS0407로 확인되면 모듈 자료의 공급 전압 3.3–5 V와 감지 거리 3–10 mm를 측정 조건의 출발점으로 삼는다. TCS3200 후보는 출력 주파수를 읽으므로 실제 모델 확인 후 MCU2의 핀과 타이머를 배정한다. [KS0407 모듈 문서](https://wiki.keyestudio.com/KS0407_Keyestudio_TCS34725_Color_Sensor), [TCS3200 데이터시트](https://look.ams-osram.com/m/664723bdb31f55db/original/TCS3200-DS000107.pdf)

#### Software

| 환경 | 용도 | 상태 |
|---|---|---|
| VS Code, PlatformIO, CMSIS, EC-STM32 | 각 MCU의 GPIO, ADC, I²C, UART, TIM 설정 | 기존 저장소 기반 · 프로젝트 펌웨어 구현 예정 |
| MCU 간 공통 정의 | Mode ID, 메시지 및 상태 전이의 의미 공유 | Mode ID 확정 · 메시지 형식 초기안 |
| PC | Bluetooth 중계 후보, 시험 중 로그 수집 | 중계 채택 및 인터페이스 TBD |
| MATLAB | 자이로 시계열·FFT, 진동 간섭, 필터 전후 SENSE 판정 비교 | 시험 계획 |

## II. Problem

### Problem Description

MCU2는 안경의 방향과 주변 반사체에 따라 달라지는 거리값에서 한 번의 접근을 한 이벤트로 구분해야 한다. MCU1은 진동 알림 후 사용자의 회전을 손잡이 모터·스피커의 진동과 구분해야 한다. 두 MCU에서 관측한 감지 시각, 사용자에게 실제 진동이 전달된 시각 및 판정 시작 시각의 차이가 SENSE 응답 시간에 미치는 영향을 측정한다.

### System Mode

| System Mode | ID | MCU1 — Lightsaber Controller | MCU2 — Force Sensing Controller |
|---|---:|---|---|
| OFF | 0 | LED 스트립과 손잡이 모터를 끄고 음향을 정지한다. 버튼 입력을 기다리며 통신을 유지한다. | 감지 표시 LED와 착용형 모터를 끄고 초음파 측정을 중지한다. MCU1 상태 메시지를 기다린다. |
| READY | 1 | 받은 색상 또는 기본 파랑으로 칼날 색을 설정하고 LED 사출 애니메이션과 Ignition Sound를 실행한다. | 사용자가 선택한 Kyber Crystal 색상 물체를 측정해 RGB 또는 색상 정보를 보낸다. |
| PLAY | 2 | 기본 발광과 Hum을 유지한다. FSR 파지 상태와 MPU6050 데이터를 측정하며 감지 이벤트를 기다린다. | 전방 거리를 주기적으로 측정한다. 유효한 접근을 감지하면 즉시 표시 LED를 켜고 SENSE_REQUEST를 보낸다. 같은 물체에 대한 재감지를 관리한다. |
| SENSE | 3 | 제한 시간 안에 자이로로 유효 동작을 판정한다. 성공 시 Output A, 실패 시 Output B를 실행하고 결과를 공유한다. | 감지 상태와 표시 LED를 유지하고 착용형 진동으로 알린다. 알림 시작을 전송하고 판정 결과를 수신한 뒤 LED와 진동 출력을 정리한다. |

OFF는 버튼과 통신이 동작하는 논리적 대기 상태다. 두 펌웨어가 공통 Mode 및 전이를 공유한다. 색상 선택, 점화, 거리 측정, 성공·실패 효과, 종료 효과는 각 Mode 내부의 함수 또는 이벤트로 처리한다.

### MCU Configuration

보드는 기존 PlatformIO의 NUCLEO-F411RE 및 CMSIS 구성을 기준으로 한다. 아래 핀은 이전 배정에서 검토를 이어갈 **후보**다. 두 MCU 각각에서 타이머·채널·DMA·IRQ 충돌과 실제 보드 연결을 대조한 뒤 배정을 확정한다. [PlatformIO 설정](../platformio.ini), [STM32F411 데이터시트](https://www.st.com/resource/en/datasheet/stm32f411re.pdf), [RM0383](https://www.st.com/resource/en/reference_manual/dm00119316-stm32f411xce-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

**MCU1 — Lightsaber Controller**

| 기능 | 주변장치 후보 | 핀 / AF 후보 | 초기 구성 및 검증 |
|---|---|---|---|
| FSR 402 | ADC1_IN0 | PA0 / Analog | 12-bit, 3.3 V 기준 분압 후보, pull 없음. 저항과 ADC 샘플 시간은 소스 임피던스 및 ADC 관측으로 결정 |
| MPU6050 | I2C1 | PB8 SCL, PB9 SDA / AF4 | Open-drain, 100 kHz 초기안, 3.3 V 풀업 및 모듈 중복 풀업 확인. AD0에 따라 0x68/0x69 |
| 진동 PWM | TIM4_CH1 | PB6 / AF2 | AF push-pull, PWM mode 1, CCR1로 duty 설정. 주파수와 최소 유지 duty 실측 |
| 버튼 | GPIO / EXTI7 | PC7 / GPIO | 풀업·GND 접점·하강 에지 후보, SYSCFG EXTI7을 C 포트로 매핑, EXTI9_5_IRQn 및 소프트웨어 디바운스 |
| WS2812 호환 스트립 | TIM3_CH2 / DMA | PB5 / AF2 | 기존 CC2 요청 DMA1 Stream 5 Channel 5 후보. SY-LD036의 비트 타이밍, 리셋 구간, 입력 레벨 및 전원 부하 검증 |
| DFPlayer Mini | USART6 | PA11 TX, PA12 RX / AF8 | 9600 baud, 8N1 초기값. TX/RX 교차, RX 사용 시 IRQ 처리. BUSY 사용과 핀 배정 TBD |
| Bluetooth | USART1 후보 | PA9/PA10 후보 | DFPlayer용 UART와 분리. 모듈 레벨과 baud TBD |
| 주기 이벤트와 SENSE 마감 | Timer Update IRQ 및 tick 후보 | 내부 타이머 TBD | ISR은 시각과 이벤트를 기록한다. 타이머·주기·우선순위 TBD |

**MCU2 — Force Sensing Controller**

| 기능 | 주변장치 후보 | 핀 / AF 후보 | 초기 구성 및 검증 |
|---|---|---|---|
| 초음파 거리 | GPIO 또는 타이머 출력(TRIG), 타이머 Input Capture(ECHO) | TBD | 에코 펄스 폭 측정, 무응답·범위 밖 측정 구분, 입력 보호 확인 |
| 컬러센서 | TCS34725면 I²C, TCS3200이면 채널 선택 GPIO와 주파수 계수 | TBD | 실물 모델 확인 후 ECHO와 타이머·핀 충돌 검토 |
| 감지 표시 LED | GPIO | TBD | 내장 또는 외부 LED 선정 후 극성·전류 확인 |
| 착용형 모터 | GPIO/PWM 및 별도 드라이버 | TBD | 기동·유지 duty, 드라이버 전원 및 진동 시작 지연 실측 |
| Bluetooth | USART 후보 | TBD | 보유 모듈 전압·역할 확인, 직접 연결/중계 시험 |
| 주기 측정·통신 시각 | tick 또는 타이머 | TBD | 거리 샘플·통신 시각을 기록하고 캡처 및 PWM과 동시 동작 검증 |
| PC 연결 | USART2 / ST-LINK VCP 후보 | PA2/PA3 후보 | 중계나 계측에 채택하면 보드 브리지와 포트 확인 |

| 검토 대상 | 확인 및 조치 |
|---|---|
| 클록 | 기존 PLL 설정의 HCLK 84 MHz, PCLK1 42 MHz, PCLK2 84 MHz는 참고값이다. 실제 클록과 APB 타이머 배수를 확인해 캡처·PWM·tick의 분해능과 범위를 산정한다. |
| 핀 및 DMA | MCU1의 PB6 모터 PWM, PB8/PB9 I²C, PB5 LED 출력, PC7 버튼 후보 사이의 대체 핀 충돌을 점검한다. TIM3_CH2의 DMA1 Stream 5 후보는 I²C1 RX/USART2 RX DMA와 중복될 수 있다. |
| USB와 UART | PA11/PA12의 USART6 후보와 MCU USB FS의 동시 사용 제약을 확인한다. MCU2에서 VCP를 쓰면 솔더 브리지와 보드 리비전을 확인한다. |
| 라이브러리·동시 실행 | I²C 다중 바이트 읽기, UART RXNE IRQ 처리, LED용 타이머 분해능을 확인한다. 에코 캡처·모터 PWM·UART 수신·자이로 수집의 누락과 지연을 부하 시험으로 비교한다. |

[보드 매뉴얼 UM1724](https://www.st.com/resource/en/user_manual/DM00105823.pdf), [I²C 라이브러리](../include/ecI2C2.c), [UART 라이브러리](../include/ecUART2.c), [PWM 라이브러리](../include/ecPWM2.c), [클록 설정](../include/ecRCC2.c), [TIM2 IRQ 예제](../tutorial/TU_TIM_Interrupt.c)

### Circuit Diagram

> **그림 07·08 · 갱신 필요.** MCU1 도면은 단일 5 V 스트립의 전원·데이터 배선으로 바꿔야 한다. MCU2 도면에는 안경 센서, 입력 보호, 표시 LED, 착용형 모터·드라이버·전원과 실제 컬러센서 배선을 추가해야 한다.

![Rev. 0.2 MCU1 배선도](../report/img/07_mcu1_circuit.png)

![Rev. 0.2 MCU2 배선도](../report/img/08_mcu2_circuit.png)

- FSR 분압 후보는 3.3 V → FSR → PA0 노드 → 기준 저항 → GND다. 파지 시 ADC 값이 높아지는 방향으로 설계하고, 무부하와 파지 분포로 저항 및 임계값을 선정한다.
- MCU1의 MPU6050과 MCU2의 I²C형 컬러센서 후보는 각 보드의 공통 GND, 모듈 풀업 전압, 배선 길이에 따른 상승 시간을 확인한다. 주파수 출력형 컬러센서를 채택하면 MCU2의 채널 선택선과 주파수 입력을 별도로 배선한다.
- 손잡이 모터의 DRV8833은 AOUT1/AOUT2에 모터를 연결하고 AIN1 PWM, AIN2 Low를 초기안으로 둔다. 착용형 모터는 MCU2에 연결한 별도 드라이버로 구동한다. 각각 VM, nSLEEP, 공통 GND와 기동 전류를 확인한다.
- 안경 센서는 송신 트리거(TRIG)의 입력 문턱과 수신 에코(ECHO)의 출력 전압을 각각 확인한다. 5 V HC-SR04 후보는 MCU 입력 핀의 허용 전압과 대조해 분압 또는 레벨 변환을 검토한다. 외부 표시 LED를 쓰면 극성과 전류 제한 저항을 선정한다.
- SY-LD036 한 줄의 5 V 전원, 데이터 입력 레벨, 전원 인입 위치를 확인한다. LED·모터·오디오 동시 부하에서 공급 전압 강하와 접지 귀환 경로를 측정한다.
- DFPlayer의 전원은 5 V 후보이며 MCU 신호 GND와 기준을 공유한다. COM-21311은 SPK1과 SPK2 사이에 연결하고 두 출력 단자 모두 GND와 분리한다.

### Mechanical Design

#### Overall Dimension — Revision 0.3

| 항목 | 기준 또는 목표 (mm) | 설계 상태 |
|---|---|---|
| 손잡이 길이 / 기본 외경 / 내경 / 기본 벽 두께 | 250 / 38 / 32 / 3 | 손잡이 설계 기준. 기본 외경은 FSR 돌출부 제외 |
| 칼날 외경 / 튜브 길이 | 25 / 1000 | 목표 치수. 구매 및 실측 전 |
| 튜브 소재 / 벽 두께 | Polycarbonate / 1.5T | 구매 후보. 실제 내경과 유효 조립 공간 실측 필요 |
| 상단 어댑터 내경 | 25.4 | 설계 치수. 출력 후 실제 지름과 끼워맞춤 검증 필요 |
| 칼날 삽입·노출 길이 / 조립 전체 길이 | TBD | 어댑터, 이탈 방지 구조 및 실제 튜브로 확정 |

> **그림 03 · 갱신 필요.** 이전 칼날과 삽입 깊이를 기준으로 그린 전체 치수도다. 현재 제작 기준은 위 표를 따른다.

![Rev. 0.2 전체 외형과 치수](../report/img/03_lightsaber_dimension.png)

#### Hilt Internal Layout

제작 기준은 상부 Shell, 하부 Shell, Front Blade Adapter, Rear Adapter의 네 솔리드 본체다. 상·하부 Shell은 Dovetail Slide로 결합한다. 내부 칸막이와 부품 지지대로 MPU6050, 손잡이 모터, DFPlayer Mini 및 스피커를 고정한다. 손잡이 하단 사각형 배선 인출구와 스피커 음향 개구의 간섭을 점검한다.

> **그림 04 · 갱신 필요.** 아래 그림과 표의 축방향 위치는 Rev. 0.2 배치 기록이다. 새 Shell·어댑터·칸막이에서 각 부품의 위치와 조립 순서를 다시 확인한다.

![Rev. 0.2 손잡이 내부 배치](../report/img/04_hilt_internal_layout.png)

| 손잡이 상단 기준 (mm) | 길이 (mm) | 이전 배치안 |
|---|---:|---|
| 0–40 | 40 | 칼날 삽입부 |
| 40–75 | 35 | MPU6050, 중심 55 mm |
| 75–155 | 80 | 파지부, 외부 FSR과 버튼 |
| 155–180 | 25 | PN-VM102, 중심 165 mm |
| 180–215 | 35 | DFPlayer Mini와 MicroSD 접근부 |
| 215–230 | 15 | 배선과 조립 여유 |
| 230–250 | 20 | 내부 스피커와 하단 음향 개구 |

MPU6050의 축을 손잡이 좌표와 정렬하고 손잡이 모터·스피커 고정부의 진동 전달을 확인한다. DFPlayer 헤더와 MicroSD 삽입·인출 공간, 스피커 고정링과 커넥터 높이를 실측한다. Ø28 mm 스피커와 손잡이 내경 Ø32 mm 사이의 명목 반경 여유는 2 mm다. 하단 인출구에서 케이블의 고정·굽힘 여유와 당김을 점검한다.

#### FSR Mounting Surface

FSR은 손잡이 외부 평면에 부착하고 테일을 배선 인입구로 통과시킨다. Push Button 장착부는 FSR과 같은 원주 방향에 둔다. 이전 평면안은 65 × 22 mm, 손잡이 상단 기준 90–155 mm, 중앙 돌출 1 mm였다. 최신 배치에서 버튼 조작, 테일 굽힘, 모서리 접촉 및 무부하 ADC 값을 확인한 뒤 세부 치수를 확정한다.

> **그림 05 · 갱신 필요.** 버튼의 원주 방향과 FSR 배선 인입구를 함께 보여주는 도면이 필요하다.

![Rev. 0.2 FSR 장착면](../report/img/05_fsr_mounting.png)

#### Blade Structure

SMG SY-LD036 한 줄을 칼날 내부 벽면에 부착하는 안을 검토한다. 1 m 제품 길이와 실제 발광 가능한 구간을 어댑터 삽입부, 납땜 여유, 끝단 마감, 절단 피치와 대조한다. 튜브를 구입하면 스트립의 접착 유지, 확산재 간섭과 둘레 방향 밝기 편차를 확인한다. 목표 외경 25 mm와 어댑터 설계 내경 25.4 mm의 명목 지름 차는 0.4 mm다. 실제 출력 공차, 칼날 이탈 방지 및 결합 강도는 별도 시험 대상이다.

> **그림 06 · 갱신 필요.** 이전 NEX 스트립 2개와 중앙 지지대 단면이다. 새 도면에는 튜브 내벽의 SY-LD036 한 줄과 어댑터를 표시한다.

![Rev. 0.2 양면 LED 칼날 단면](../report/img/06_blade_cross_section.png)

#### Wearable Sensor Mount

안경 전면에 초음파 송수신부를 고정해 착용자가 바라보는 방향을 측정한다. 고개를 돌리거나 광선검 소품을 움직일 때 센서가 읽는 물체, 시야 가림, 배선 당김을 확인한다. MCU2·전원의 착용 위치와 모터가 피부에 진동을 전달할 위치는 착용 시험에서 정한다.

## III. Algorithm

### Logic Design

두 MCU는 독립적으로 초기화하고 OFF에서 통신을 유지한다. 각 Mode에서 센서 처리, 출력 제어, 통신, 상태 전이를 분리한다. 타이머와 입력 캡처는 시각·이벤트를 기록하고 메인 루프가 이를 소비하는 비차단(non-blocking) 실행을 우선 검토한다. LED 애니메이션이나 음원 재생 중에도 상태 메시지와 종료 입력을 처리하는지 시험한다.

| 입력 / 이벤트 | 판정 또는 생성 | 처리 |
|---|---|---|
| 버튼 입력 / 종료 요청 | MCU1에서 접점 디바운스 | OFF에서 활성화, 활성 Mode에서 종료 처리 |
| 파지 상태 | MCU1이 FSR 무부하·파지 분포를 측정 | PLAY에서 기록. 반응 판정과의 결합 여부 TBD |
| 색상 / 준비 완료 | MCU2가 색상 유효성을 평가하고 준비 상태를 알림 | MCU1이 RGB 또는 기본 파랑을 선택하고 READY 출력을 진행 |
| 유효 거리 / 감지 | MCU2가 유효한 새 거리값과 감지 기준을 비교 | 재감지가 허용된 PLAY에서 표시 LED 점등 및 SENSE_REQUEST 발행 |
| 진동 알림 시작 | MCU2가 착용형 모터 구동을 시작 | CUE_STARTED 전송 후보. 구동 명령과 실제 진동 사이의 차이는 실측 |
| 유효 동작 / 응답 만료 | MCU1이 SENSE 응답창에서 자이로 샘플 평가 | 해당 이벤트의 성공 또는 실패를 한 번 결정하고 결과 효과 실행 |
| 결과 처리 완료 | MCU1 출력 완료 및 MCU2 결과 수신 | 착용형 출력을 정리하고 PLAY로 복귀. 거리 해제 조건에 따라 재감지 허용 |

### System Architecture

| 주체 | 담당 |
|---|---|
| MCU1 — Lightsaber Controller | FSR402·MPU6050·버튼 입력, SY-LD036·손잡이 모터·DFPlayer 제어, SENSE 반응 판정과 결과 전송 |
| MCU2 — Force Sensing Controller | Kyber Crystal 색상 전달, 안경 앞 거리 측정과 재감지 관리, 감지 표시 LED와 착용형 모터 제어, 알림 시각과 상태 공유 |
| PC (선택) | Bluetooth 중계 후보 및 시험 로그 관찰. 화면 기반 게임 규칙 채택 여부는 별도 검토 |

> **그림 02 · 갱신 필요.** 기존 그림에서는 MCU2가 라운드와 점수를 관리한다. 착용형 센서·출력과 두 MCU 사이의 Mode·감지·판정 정보 흐름으로 갱신한다.

![Rev. 0.2 시스템 구조](../report/img/02_system_architecture.png)

### Communication Protocol

Bluetooth로 두 펌웨어의 Mode와 이벤트를 공유한다. 초기안에서는 MCU1이 기준 Mode를 결정해 전송하고 MCU2가 동기화한다. MCU1의 논리적 상태 결정권은 Bluetooth 연결을 개시하는 Master 역할과 별개다. 일반적인 HC-06은 Slave 전용이므로 양쪽 보유 모듈의 모델·펌웨어와 Master 지원 여부를 확인한다. 연결을 개시할 모듈이 있는 경우 직접 연결을 시험하고, 양쪽이 Slave 전용이면 PC 중계를 검토한다. 최종 구성은 TBD다.

| Message 후보 | Direction | Description |
|---|---|---|
| MODE | MCU1 → MCU2 | 현재 Mode ID와 전이 정보 |
| ACK | MCU2 → MCU1 | Mode 수신 확인 |
| COLOR | MCU2 → MCU1 | 측정한 RGB 또는 색상 정보와 유효 여부 |
| READY_DONE | MCU2 → MCU1 | MCU2의 준비 완료 |
| SENSE_REQUEST | MCU2 → MCU1 | PLAY에서 새로 감지한 물체 접근 이벤트 |
| DISTANCE | MCU2 → MCU1 | 측정 거리 정보 |
| CUE_STARTED | MCU2 → MCU1 | 착용형 진동 알림 시작 정보 |
| RESULT | MCU1 → MCU2 | 해당 SENSE 이벤트의 성공 또는 실패 |
| STATUS | 양방향 | 시스템 및 통신 상태 |

메시지 이름과 내용은 초기안이다. 프레임 형식, Sequence ID, ACK 적용 범위, 재전송 한도, 통신 타임아웃과 단절·재연결 정책은 TBD다. 지연·중복된 감지 요청이나 이전 결과를 수신할 때 한 접근에 알림과 결과가 중복되지 않는지 시험한다.

### State Diagram

| 현재 Mode | 전이 조건 | 다음 Mode / 동작 |
|---|---|---|
| OFF | 시스템 활성화 입력 | READY / 색상 측정과 점화 시작 |
| READY | 점화 및 게임 준비 완료 | PLAY / 기본 발광과 Hum, 주기적인 거리 측정 시작. 세부 진입 조건 TBD |
| PLAY | MCU2가 전방 물체를 감지해 SENSE_REQUEST 전달 | SENSE / Mode 공유, 착용형 진동 알림과 반응 판정 |
| SENSE | 사용자 반응 판정 및 Output A 또는 Output B 완료 | PLAY / 결과 공유, 착용형 출력 정리, 기본 발광과 Hum 복귀 |
| 활성 Mode(READY, PLAY, SENSE) | 종료 요청 또는 시스템 중단 조건 | OFF / 종료 효과가 있으면 마친 뒤 주요 출력 비활성화. 통신 장애 처리 정책 TBD |

> **그림 09 · 갱신 필요.** 이전 상태도는 점화·성공·실패 등을 개별 상태로 표현한다. 현재 Mode와 전이 조건은 위 표를 따른다.

![Rev. 0.2 상태 다이어그램](../report/img/09_state_diagram.png)

### Game Algorithm

READY에서 MCU2는 사용자가 고른 색상 물체(젤리 등)를 일정한 거리·조명에서 측정한다. TCS34725 후보는 RGBC의 Clear 채널 저신호·포화와 반복값의 안정성을 검사한다. TCS3200 후보는 채널별 주파수로 색상을 보정한다. 유효한 색은 보라색 등 중간색까지 RGB로 표현하고, 측정에 실패하거나 유효한 색이 없으면 RGB(0, 0, 255)를 적용한다.

**방식 B — 물체 감지 이후 사용자의 반응 판정**

1. PLAY에서 MCU2가 안경 앞의 거리를 주기적으로 측정한다. 에코가 없거나 측정이 유효하지 않으면 감지 판정에서 제외한다.
2. 재감지가 허용된 상태에서 유효 거리가 설정 거리 이내이면 물체 접근 이벤트를 생성한다.
3. MCU2는 감지 직후 Detection Indicator LED를 켠다.
4. MCU2는 MCU1에 SENSE_REQUEST를 전송한다.
5. MCU1과 MCU2가 SENSE 진입을 공유한다. MCU1이 MODE를 보내는 방식은 초기안이다.
6. MCU2가 감지 상태와 LED를 유지하며 착용형 모터로 사용자에게 알리고, 알림 시작 정보를 전달한다.
7. MCU1이 제한 시간 안의 MPU6050 자이로 샘플로 유효한 사용자 동작을 판정한다.
8. 유효 동작이 있으면 MCU1은 Output A, 시간 내 유효 동작이 없으면 Output B를 실행한다. MCU2에 해당 결과를 전달한다.
9. 결과 출력이 끝나면 MCU2는 LED·진동을 정리하고 두 MCU는 PLAY로 복귀한다. 물체가 계속 앞에 있으면 같은 접근으로 다시 알리지 않는다.

재감지 초기안은 감지 거리와 해제 거리를 분리하고 유효한 이탈 측정을 확인한 뒤 다음 접근을 허용하는 것이다. 두 거리, 연속 측정 횟수, LED 유지 시간과 정확한 소등 조건은 TBD다. 진동 구동, CUE_STARTED 수신, 자이로 수집 및 응답창 시작의 세부 순서와 우선순위는 통합 시험에서 조정한다. Output A/B의 LED·손잡이 진동·음향 패턴도 TBD다.

> **그림 10·14 · 갱신 필요.** 두 그림은 기존 게임 순서와 고정 슬롯을 보여준다. 접근 감지, 표시 LED 점등, 무선 전송, 실제 진동 시작, 응답창, 결과 및 재감지 시각으로 바꿔야 한다.

![Rev. 0.2 게임 순서도](../report/img/10_game_flowchart.png)

![Rev. 0.2 라운드 타이밍](../report/img/14_timing_diagram.png)

**이전 게임 규칙 · 유지 여부 TBD.** PC 가상 상대의 방향 제시, 6라운드·30초 게임, 5초 슬롯, 1초 응답창, 4회 이상 성공 시 승리는 Rev. 0.2의 규칙이다. 새 시뮬레이터의 요구사항과 합격 기준은 현재 Mode 및 SENSE 검증표를 따른다.

### Motion Detection

1. MCU1의 MPU6050을 손잡이 좌표축에 맞추고, 정지 상태에서 X·Y·Z축 각속도 바이어스와 노이즈를 측정한다.
2. SENSE에서 각속도와 샘플 시각을 기록한다. 축별 값, 부호와 지배 회전축, 각속도 크기, 동작 지속 시간을 후보 특징으로 비교한다. 각속도 크기의 단일 임계값은 후보 중 하나다.
3. 라벨링한 반응 동작과 무동작을 비교해 제한 시간 내 유효 동작을 결정할 조건을 정한다. 모터·스피커 작동 및 필터 적용 전후에 성공 검출률, 무동작 오탐률과 지연을 함께 측정한다.

> **그림 11 · 갱신 필요.** 손잡이 내부 진동 전달의 참고도다. 110 mm 이격과 검출 중 저 duty는 이전 배치·실험 후보이며, 새 고정부의 이격과 출력 조건은 실측해야 한다.

![Rev. 0.2 진동 전달 경로](../report/img/11_vibration_interference.png)

| Parameter | 확인 방법 | Status |
|---|---|---|
| Gyroscope Threshold | 정지·동작 분포 비교 | TBD |
| Gyroscope Sampling Period | 동작 대역과 실제 샘플 간격·누락 비교 | TBD |
| Minimum Motion Duration | 짧은 진동과 유효 동작의 지속 시간 비교 | TBD |
| Motion Detection Algorithm | 축·부호·크기·지속 시간 후보의 성능 비교 | TBD |
| SENSE Response Timeout | 실제 알림부터 동작·판정까지 지연 실측 | TBD |
| Ultrasonic Detection Distance | 거리·각도·대상별 접근 측정 | TBD |
| Ultrasonic Release Distance | 경계 부근 정지 및 이탈·재접근 반복 | TBD |
| Vibration PWM Duty | 손잡이·착용형 모터별 기동, 유지, 체감 실측 | TBD |
| Digital LPF Cut-off Frequency | FFT 및 필터 전후 판정 지연 비교 | TBD |
| Timer Configuration | 타이머·채널·주기·핀 및 동시 사용 검증 | TBD |
| Interrupt Priority | 부하 중 측정 누락·IRQ 지연 관측 | TBD |
| Task Execution Priority | 통신·출력·샘플링 순서와 마감 검증 | TBD |
| Communication Timeout | Bluetooth 지연·유실·재연결 실험 | TBD |

### Digital LPF

> **그림 12 · 부분 갱신 필요.** 내부 DLPF와 소프트웨어 필터 경로는 참고할 수 있다. 마지막 방향 분류 블록을 SENSE 유효 동작 판정으로 갱신한다.

![Rev. 0.2 필터 신호 경로](../report/img/12_digital_lpf.png)

초기 검토 대상은 샘플링된 자이로 각 축에 적용하는 1차 소프트웨어 저역통과필터다.

$$
y[k]=\alpha y[k-1]+(1-\alpha)x[k]
$$

$$
\tau=\frac{1}{2\pi f_c}
$$

$$
\alpha=e^{-T_s/\tau}
$$

| 기호 | 물리적 의미 |
|---|---|
| $x[k]$ | 현재 센서 측정값 |
| $y[k]$, $y[k-1]$ | 이번 필터 출력과 직전 필터 출력 |
| $T_s$ | 샘플 간격(s) |
| $f_c$ | 설계에 사용하는 차단 주파수(Hz) |
| $\tau$ | 대응하는 연속계의 시정수(s) |
| $\alpha$ | 이전 출력의 가중치를 정하는 무차원 필터 계수 |

MPU6050 내부 DLPF는 센서 출력에 적용되며 CONFIG의 DLPF_CFG에 따라 대역폭·지연과 샘플 분주 기준이 달라진다. STM32 소프트웨어 LPF는 수신 완료된 샘플을 처리한다. 낮은 차단 주파수는 진동 감쇠를 늘리지만 위상 지연과 반응 판정 지연을 키울 수 있다. FFT를 확보한 뒤 실제 동작 대역을 기준으로 차단 주파수 후보를 선정하고, 첫 샘플로 필터를 초기화하여 시작 과도 현상을 줄인다. 센서 읽기 전에 접혀 들어온 주파수 성분은 소프트웨어 LPF로 복원할 수 없으므로 내부 대역폭과 샘플 레이트를 함께 검토한다. [MPU6050 레지스터 맵](https://cdn.sparkfun.com/datasheets/Sensors/Accelerometers/RM-MPU-6000A.pdf)

### Sound Control

| 시점 | 재생 음원 / 정책 |
|---|---|
| OFF | 음향 정지 |
| READY | LED 사출과 함께 Ignition Sound 재생 |
| PLAY | 기본 발광과 함께 Hum Sound 반복 |
| SENSE / PLAY 복귀 | Output A/B의 음원 사용 여부와 패턴 TBD. 결과 출력 완료 후 PLAY의 Hum으로 복귀 |
| 활성 Mode 종료 | 종료 효과의 사용 여부와 세부 패턴 TBD. OFF 진입 시 정지 |

> **그림 13 · 부분 갱신 필요.** DFPlayer와 스피커 연결은 참고할 수 있다. 라운드 효과 및 승패 재생 순서를 네 Mode의 재생 정책으로 교체한다.

![Rev. 0.2 DFPlayer 배선 및 재생 순서](../report/img/13_sound_system.png)

DFPlayer는 한 번에 한 트랙을 재생하므로 상태 전환 때 Hum과 효과음을 교대한다. MicroSD 파일 순서와 명령 매핑을 고정하고, 재생 완료는 UART 상태 또는 BUSY 후보 핀으로 확인한다. LED 시각과 UART 발행 시각, 실제 음향 시작 시각을 기록해 지연을 비교하고 동기화 허용 범위를 정한다.

스피커는 모듈의 SPK1/SPK2 차동 출력에 직접 연결한다. 음량 명령의 숫자만으로 전력을 판정할 수 없으므로, 최악 음원과 공급 전압에서 4 Ω 시험 부하 양단의 오디오 대역 차동 RMS를 측정한다. 저항성 시험 부하에서 2.5 W의 기준은 약 3.16 V RMS다. 실제 스피커의 임피던스와 발열·음질도 확인한 뒤 음량 상한을 정한다. 동시 LED·모터·음향 부하에서 공급 전압 강하와 리셋 여부, 스피커 장착 상태의 IMU 간섭도 확인한다. [DFRobot DFR0299](https://wiki.dfrobot.com/dfr0299), [SparkFun COM-21311](https://www.sparkfun.com/thin-speaker-4-ohm-2-5w-28mm.html)

### Code

MCU1과 MCU2의 프로젝트 펌웨어는 향후 각각 구현한다. 두 펌웨어는 공통 Mode ID와 통신 메시지 정의를 사용하고, Mode별 처리에서 센서·출력·통신·전이 함수를 호출하는 구조를 검토한다. 타이머 인터럽트, Input Capture, PWM, UART, ADC, I²C는 기존 실습에서 참고할 수 있다. [Input Capture 실습](../lab/LAB_TIMER_ICAP.c), [SmartHome USART6 사용 예](./EC2026_SmartHome.c), [TIM2 인터럽트 예제](../tutorial/TU_TIM_Interrupt.c), [EXTI 초기화](../include/ecEXTI2.c), [ADC 라이브러리](../include/ecADC2.c)

## IV. Results and Demo

### Experimental Plan

부품 단위 시험 후 착용 상태와 통합 동작을 시험한다. 시험 버전, 조립 상태, 전원 조건, 두 모터 각각의 duty, 스피커 음원·음량, 원시 로그 경로를 기록한다. 아래 A–G의 Motor는 **MCU1 손잡이 모터**다. MCU2의 착용형 모터는 별도로 구동하여 사용자에게 실제 알림이 전달되는 시각과 체감을 측정한다. 각 시험의 수치 합격 기준은 측정 전에 정하며 결과는 TBD다.

| 실험 | Motor (손잡이) | Speaker | Motion |
|---|---|---|---|
| A | OFF | OFF | 정지 |
| B | ON | OFF | 정지 |
| C | OFF | ON | 정지 |
| D | ON | ON | 정지 |
| E | OFF | OFF | 사용자 동작 |
| F | ON | ON | 사용자 동작 |
| G | Reduced PWM | ON | 사용자 동작 |

- A–D는 고정·자세를 동일하게 두고 손잡이 모터와 스피커가 정지 자이로 신호에 기여하는 정도를 비교한다. E–G는 유효 동작과 무동작을 반복하고 영상 또는 독립 이벤트 로그로 시작·종료 시각을 라벨링한다. G는 저 duty에서의 회전 유지와 손잡이 촉각도 기록한다.
- MATLAB에 자이로 3축, 샘플 시각, 모터 duty 및 음향 상태를 입력한다. 기존 6축 로깅을 사용하면 가속도는 진동 비교용 보조 채널로 기록한다. 샘플 간격과 누락, 축별 평균을 제거한 RMS를 비교하고 동일 길이의 유효 구간에 Hann 창을 적용한다. 창 보정과 단측 스펙트럼 스케일을 기록하고 FFT로 지배 주파수를 찾는다. 주파수 분해능은 $f_s/N$이다.
- SENSE 샘플 주기는 TBD다. 진동 대역 분석에는 별도 고속 로깅을 검토한다. 분석하려는 대역에 맞춰 센서 내부 대역폭, 실제 샘플률과 전송량을 확인하고 다운샘플링 전 대역을 제한한다. [MPU6050 레지스터 맵](https://cdn.sparkfun.com/datasheets/Sensors/Accelerometers/RM-MPU-6000A.pdf)
- 같은 원시 로그를 소프트웨어 LPF 없이 처리한 경우와 여러 차단 주파수에서 비교한다. 내부 DLPF 설정의 영향은 동일 동작을 다시 취득해 평가한다. RMS·FFT 피크 감소와 함께 유효 동작 검출률, 무동작 오탐률 및 판정 지연을 비교한다.
- 착용 시험은 기준 거리에서 접근·정지·이탈·재접근하는 순서로 반복한다. 대상의 재질·각도, 고개 방향과 광선검이 센서 앞을 지나는 경우를 구분해 기록한다. 감지·표시 LED·Bluetooth 송수신·실제 진동 시작·자이로 판정·결과 출력 시각은 공통 계측 시간축에서 비교한다.

### Component Test

| Component | Test Item | Method | Success Criteria | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| FSR | Grip Detection | 무부하/파지 반복, ADC 분포 기록 | 파지/해제 구분, 히스테리시스 경계 안정 | TBD | TBD |
| MPU6050 | Calibration | 정지 및 축 정렬 자세에서 오프셋 수집 | 보정 후 바이어스와 축 오차 허용값 TBD 이내 | TBD | TBD |
| MPU6050 | Gyroscope Motion Detection Test | 3축 각속도로 라벨링된 유효 동작과 무동작을 후보 알고리즘별 비교 | 검출률·오탐률·지연 목표 TBD 충족 | TBD | TBD |
| 컬러센서 | Color Recognition | 구매 모델 확인 후 거리·조명·색상 물체별 반복 | 기준색과 중간색 표현, 분류 목표 TBD 충족 | TBD | TBD |
| 컬러센서 / LED | Default Blue Color | 무효 색 또는 저신호 유도 | 기본 RGB(0, 0, 255) 적용 | TBD | TBD |
| SY-LD036 | Color Representation / Lighting Animation | 기본·중간색과 사출 프레임, 데이터 파형 확인 | 단일 스트립에서 채널 순서·발광 순서 일치, 부품 타이밍 충족 | TBD | TBD |
| 초음파 센서 | Ultrasonic Distance Measurement Test | 기준 거리·각도에서 에코 폭과 계산 거리 비교, 무응답 포함 | 허용 오차 TBD 충족, 무응답을 별도 처리 | TBD | TBD |
| 초음파 센서 | Object Detection Threshold Test | 경계를 양방향으로 통과하며 감지·해제 지점 기록 | 선정한 감지·해제 조건에서 각각 전환 | TBD | TBD |
| MCU2 LED | Detection Indicator LED Test | 감지 시각과 LED 점등·소등 파형 관측 | 감지 직후 점등, 선정한 유지·소등 정책 준수 | TBD | TBD |
| 착용형 모터 / 드라이버 | Wearable Vibration Feedback Test | 착용 상태에서 기동 전류·PWM·진동 시작과 체감 기록 | SENSE 알림을 인지하고 종료 후 정지, 인지율 목표 TBD | TBD | TBD |
| 손잡이 DRV8833 | Motor PWM Control | 제어 파형과 출력 duty 비교 | 명령 duty에 따라 가변, 허용오차 TBD | TBD | TBD |
| 손잡이 PN-VM102 | Vibration Feedback | 정상·저 duty에서 회전과 파지 체감 확인 | 기동·유지·촉각 조건을 측정해 사용 범위 결정 | TBD | TBD |
| 버튼 | Push Button and EXTI | 단·연속 입력, 바운스 파형 기록 | 유효 입력당 이벤트 한 번 | TBD | TBD |
| DFPlayer | UART Communication | 명령 및 상태 응답 캡처 | 대상 트랙 제어와 통신 포맷 일치 | TBD | TBD |
| DFPlayer | Sound Playback | Hum 반복, 효과 전환, Hum 복귀 | 트랙 순서 일치, 지연 기준 TBD | TBD | TBD |
| COM-21311 | Speaker Sound Quality | 음량 변화, 최대 트랙 및 차동 RMS 측정 | 청취 기준 TBD 충족, 정격 2.5 W 준수 | TBD | TBD |

### Integration Test

| Component | Test Item | Method | Success Criteria | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| MCU1 / MCU2 | MCU1 / MCU2 Mode Synchronization Test | 정상 전이와 각 활성 Mode 종료에서 두 보드의 Mode ID·출력 비교 | 전이 후 Mode ID 일치, 지연·중복 요청으로 출력 중복 없음 | TBD | TBD |
| Bluetooth | Bluetooth Communication Delay Test | 동일 시간축에서 MODE·SENSE_REQUEST·CUE_STARTED·RESULT 송수신 측정 | 메시지별 지연 분포 확보, 선정한 시간 예산 TBD 충족 | TBD | TBD |
| Bluetooth | Communication Loss Test | READY·PLAY·SENSE에서 끊김·지연·중복 및 재연결 유도 | 확정할 단절·복구 정책에 맞는 Mode·출력, 이전 결과 중복 실행 없음 | TBD | TBD |
| MCU1 / MCU2 | SENSE Success / Failure Test | 알림 후 유효 동작, 무동작, 시간 만료 후 동작을 각각 재현 | 제한 시간 내 유효 동작만 A, 나머지 B. 한 번 출력 후 양쪽 PLAY 복귀 | TBD | TBD |
| MCU1 / MCU2 | SENSE Response Time Test | 감지부터 진동, 실제 동작, 판정, 결과까지 구간별 시각 계측 | 응답창 기준 시각과 실제 진동의 차이 측정, 선정한 시간 예산 TBD 충족 | TBD | TBD |
| MCU2 | Repeated Detection Prevention Test | 같은 물체를 경계에서 유지하고, 이탈 후 다시 접근 | 한 접근당 한 건, 해제 조건을 충족한 뒤에는 새 감지 허용 | TBD | TBD |
| 두 보드 주변장치 | Peripheral and Interrupt Priority Test | LED 전송·PWM·에코 캡처·UART·자이로 수집 동시 부하에서 IRQ 지연과 샘플 누락 측정 | 주기·누락·지연 목표 TBD 충족, 우선순위 결정 근거 확보 | TBD | TBD |
| MCU1 | Timer Interrupt | ISR 시각 또는 GPIO 파형 기록 | 선정한 주기와 지터 허용치 TBD 충족 | TBD | TBD |
| IMU / 손잡이 모터·스피커 | Motion under Motor Vibration / during Sound Playback | A–G의 정지·반응 데이터를 조건별 비교 | 유효 동작 검출·오탐·촉각 목표 TBD 충족 | TBD | TBD |
| MCU1 | Digital LPF Performance | 동일 로그의 필터 전후 스펙트럼·판정·지연 비교 | 진동 억제 목표 TBD 및 SENSE 응답 시간 충족 | TBD | TBD |
| LED / 음향 | LED and Sound Synchronization | 광출력·마이크·명령 시각 동시 기록 | READY 점화 시 출력 시간차 목표 TBD 충족 | TBD | TBD |
| 두 보드 전원 | Power Supply Stability | 각 보드에서 최대 예상 LED·진동·음향·통신 부하 시험 | 전원 레일 허용 범위 내 유지, 리셋 0회 | TBD | TBD |
| MCU2 착용부 | Wearable System Stability Test | 착용 중 고개와 몸을 움직이며 측정·알림·접속·고정 관찰 | 정상 측정과 인지 가능한 알림 유지, 이탈·배선 접촉 불량 없음 | TBD | TBD |

### Mechanical Test

| Component | Test Item | Method | Success Criteria | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| 전체 부품 | Component Dimension Measurement | 캘리퍼로 보드·커넥터·배선 포함 실측 | CAD 기준 및 공차 TBD에 적합 | TBD | TBD |
| 손잡이 | Hilt Grip Comfort | 여러 손 크기의 파지와 반복 동작 | 파지 유지 및 체감 기준 TBD 충족 | TBD | TBD |
| FSR | FSR Mounting Surface | 평면·모서리 및 무부하 ADC 점검 | 초기 압력 영향이 목표 TBD 이내, 테일 안정 | TBD | TBD |
| Shell / 어댑터 | Shell and Adapter Fit | 네 솔리드의 출력 치수, Dovetail 미끄럼, 전·후 어댑터 장착과 반복 조립 검사 | 조립 가능, 결합 공차와 강도 목표 TBD 충족 | TBD | TBD |
| 칼날 | Blade Assembly / Retention | 실제 튜브·상단 어댑터 실측 후 삽입·당김·비접촉 동작 시험 | 이탈 방지 구조 유지, 스트립·배선 간섭 없음 | TBD | TBD |
| 스트립 | Blade Lighting | 내벽 접착 및 확산재 조립 후 길이·둘레 방향 밝기와 발열 관찰 | 접착 유지, 발광 균일성·온도 목표 TBD 충족 | TBD | TBD |
| 내부 부품 | Component Mounting | 칸막이·지지대에서 IMU 축과 모터 이격, 버튼과 FSR 방위 확인 | 조립 후 위치 유지, 배선·조작 간섭 없음 | TBD | TBD |
| DFPlayer | MicroSD Accessibility | 조립 상태에서 전원을 끄고 삽입·인출 | 카드 접근 및 반복 인출 가능 | TBD | TBD |
| 스피커 | Sound Vent | 장착 전후 음량·잡음 측정 | 개구 확보, 음질과 음량 기준 TBD 충족 | TBD | TBD |
| 배선 | Cable Routing | 하단 사각 인출구와 안경 마운트에서 당김·걸림 관찰 | 동작 범위 내 걸림·접촉 불량 없음 | TBD | TBD |
| 전체 | Weight and Center of Mass | 저울 및 균형점으로 질량·축 위치 측정 | 목표 질량·균형 기준 TBD 충족 | TBD | TBD |
| 내부 부품 | Stability during Non-contact Motion | 지정 동작 반복 전후 고정과 기능 점검 | 고정 위치 유지, 기능 중단 없음 | TBD | TBD |
| 안경 마운트 | Wearable Mount Fit | 머리 방향 전환 전후 센서 정렬, 시야와 배선 점검 | 방향 유지, 시야·착용감 목표 TBD 충족 | TBD | TBD |

### Results

| 기록 항목 | 입력 양식 |
|---|---|
| 제작 사진, 펌웨어 리비전, 실험 일자 | TBD |
| 실험 로그·MATLAB 결과 파일·검증표 | TBD |
| 시연 영상 및 시연 기록 | TBD |
| 시연 순서 (계획) | 버튼 활성화 → Kyber Crystal 색상 선택과 점화 → PLAY 중 전방 물체 접근 → 표시 LED·착용형 진동 → SENSE 반응 성공 또는 실패 → 결과 출력과 PLAY 복귀 → 종료 |

### Analyze Your Results

| 평가 지표 | 집계 기준 | 결과 |
|---|---|---|
| 거리 오차 및 재감지 | 기준 거리 대비 오차, 한 번 접근한 동안의 중복 횟수와 이탈·재접근 후 누락 횟수 | TBD |
| 반응 검출률 / 오탐률 | 성공으로 판정한 유효 동작 수 / 라벨링된 유효 동작 수, 거짓 성공 수 / 무동작 응답창 수 | TBD |
| 잡음·스펙트럼 | A–D의 축별 평균 제거 RMS, 지배 주파수, F/G 및 필터 전후 변화 | TBD |
| 응답 지연 | 감지→점등·실제 진동, 진동→사용자 동작, 동작→판정, 판정→PLAY 복귀를 각각 기록 | TBD |
| 두 MCU의 상태 일치 | Mode 불일치 시간, 통신 지연, 한 이벤트의 결과 중복·누락 횟수 | TBD |

## V. Reference

1. 보고서 구조, 기능 요구사항과 시연 기준. [Young-Keun Kim, EC Design Project](https://ykkimhgu.github.io/EC-STM32F4-Book/chapters/ch18-project/01-design-project.html)
2. 핀 정의, AF, ADC, DMA, 타이머·USART·I²C, 보드 커넥터 및 VCP. [ST STM32F411 데이터시트](https://www.st.com/resource/en/datasheet/stm32f411re.pdf), [ST RM0383](https://www.st.com/resource/en/reference_manual/dm00119316-stm32f411xce-advanced-armbased-32bit-mcus-stmicroelectronics.pdf), [ST UM1724](https://www.st.com/resource/en/user_manual/DM00105823.pdf)
3. 압력에 따른 FSR 저항과 제품군. [Interlink Electronics FSR 400 Series](https://www.interlinkelectronics.com/fsr-400-series)
4. IMU 출력, DLPF 및 샘플 분주. [TDK InvenSense MPU6050 제품 사양](https://d229kd5ey79jzj.cloudfront.net/974/MPU-6000-Datasheet1.pdf), [MPU6050 레지스터 맵](https://cdn.sparkfun.com/datasheets/Sensors/Accelerometers/RM-MPU-6000A.pdf)
5. 컬러센서 후보별 인터페이스. [Keyestudio KS0407](https://wiki.keyestudio.com/KS0407_Keyestudio_TCS34725_Color_Sensor), [ams OSRAM TCS3200 데이터시트](https://look.ams-osram.com/m/664723bdb31f55db/original/TCS3200-DS000107.pdf)
6. 모터 규격과 PWM 입력 동작. [디바이스마트 PN-VM102](https://www.devicemart.co.kr/goods/view_contents?no=1312914&setMode=pc&zoom=1), [TI DRV8833](https://www.ti.com/product/DRV8833)
7. UART, 트랙 제어, 직접 구동 단자와 스피커 정격. [DFRobot DFR0299](https://wiki.dfrobot.com/dfr0299), [SparkFun COM-21311](https://www.sparkfun.com/thin-speaker-4-ohm-2-5w-28mm.html)
8. 초음파 센서 후보의 신호 전압과 3.3 V 입력 연결 검토. [Adafruit Ultrasonic Sonar Distance Sensors](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors?view=all)

## Appendix

### Troubleshooting

| 관찰 증상 | 진단 순서 | 상태 |
|---|---|---|
| Kyber Crystal 색상 인식 실패 | 구매 모듈 표기 → I²C 응답 또는 주파수 출력 → 조명·거리·포화 → 기준색 보정 및 기본 파랑 | 점검 계획 |
| 물체 접근에도 알림 없음 | PLAY 여부 → TRIG/ECHO 레벨·에코 폭 → 거리 유효성 → 표시 LED → SENSE_REQUEST·MODE → 모터 드라이버와 전원 | 점검 계획 |
| 같은 물체에서 반복 알림 | 유효 거리 로그 → 감지·해제 경계 → 재감지 허용 시점 → 중복 요청 여부 | 점검 계획 |
| 정지 중 반응 성공 | 손잡이 모터·음향 조합 A–D → 축별 FFT → 고정 상태 → 필터·임계값 후보 | 점검 계획 |
| 모터 저 duty에서 촉각 소실 | 두 모터의 기동·유지 파형 → 공급 전압 → 고정 및 착용 체감 | 점검 계획 |
| 효과 후 Hum 미복귀 | 트랙 번호 → UART 응답·BUSY → 완료/타임아웃 이벤트 → PLAY 복귀 | 점검 계획 |
| 강한 출력에서 MCU 재시작 | 동시 부하 전류 → 레일 변동 → 전원·접지 경로 → 커넥터 접촉 | 점검 계획 |
| SENSE 응답 누락 또는 Mode 불일치 | 양쪽 Mode → 감지·알림 시작 송수신 시각 → 실제 진동 → 응답창 기준 → 지연·단절·이전 메시지 확인 | 점검 계획 |

### Unresolved Technical Issues

- [ ] 컬러센서 실물과 기존 BOM / Test & Validation 시트 대조. 모델별 인터페이스와 보정 방법 확정
- [ ] 안경 센서·드라이버·착용형 모터·전원 선정, TRIG/ECHO 레벨·입력 보호, 표시 LED 방식·핀 결정
- [ ] 감지·해제 거리, 초음파 측정 주기, 에코 무응답·경계 흔들림·재감지 처리 결정
- [ ] READY 완료 조건, 표시 LED 유지·소등과 SENSE 종료 처리, Output A/B 패턴 확정
- [ ] SENSE 응답창의 시작 기준과 제한 시간, 자이로 샘플 주기·임계값·최소 동작 시간 및 판정 알고리즘 선정
- [ ] 두 모터의 기동·유지 duty와 체감 측정. 손잡이 모터·스피커의 진동 스펙트럼, IMU 이격, Digital LPF 차단 주파수 검증
- [ ] 보유 Bluetooth 모듈의 Master/Slave 지원 확인 후 직접 연결 또는 PC 중계 결정
- [ ] 공통 Mode 동기화, 프레임·Sequence ID·ACK·재전송·통신 타임아웃·단절 복구 정책 검증
- [ ] MCU별 핀·타이머·DMA 배정, Interrupt Priority와 Task Execution Priority, 전체 시스템 동시 부하 검증
- [ ] 실물 치수·커넥터 및 배선 대조. Shell·Dovetail·어댑터의 출력 공차, 칼날 이탈 방지와 결합 강도 검증
- [ ] FSR 돌출부 파지감과 버튼 접근성, 내부 고정·MicroSD 접근·스피커 개구, 하단 인출구 확인
- [ ] 튜브 구매·실측, SY-LD036 폭·절단 피치·내벽 접착·LED 균일성, 각 보드 전원 안정성 검증
- [ ] DFPlayer Hum 및 효과 전환, 착용형 센서 방향과 고정·전원 사용 시간, 비접촉 통합 시연 검증
- [ ] PC 가상 상대와 이전 라운드·점수 규칙의 유지 여부 결정
- [ ] 그림 01–14의 개념·구조·배선·기구·판정·음향·타이밍을 각 본문의 갱신 표시에 맞춰 수정

### CAD Design Parameters

| 변수 | 설계 기준 또는 목표 | 기준 / 검토 |
|---|---|---|
| Hilt L / OD / ID / wall | 250 / 38 / 32 / 3 mm | 기본 원통 치수. FSR 돌출부 제외 |
| Shell / adapter bodies | 4개 | 상·하부 Shell, Front Blade Adapter, Rear Adapter. Shell은 Dovetail Slide 결합 |
| Blade OD / L | 25 / 1000 mm 목표 | 튜브 구매 전. 실제 삽입·노출·전체 길이 TBD |
| Tube material / wall | Polycarbonate / 1.5T 후보 | 구매·실측 후 내벽 스트립과 확산재 간섭 확인 |
| Front Blade Adapter ID | 25.4 mm 설계 | 실물 튜브와 출력 공차 확인, 이탈 방지·강도 검증 |
| LED Strip | SY-LD036 × 1, 1 m | 5 V, 144 LED/m, WS2812 호환. 내벽 부착 검토 |
| FSR / Button | 같은 원주 방향 | 평면·배선 인입구·버튼 고정부 세부 치수 확인 |
| 내부 지지 / 하단 배선 | 칸막이·부품 지지대 / 사각 인출구 | 부품 위치, 음향 개구, 케이블 굽힘 여유 실측 |
| 착용형 마운트 | 크기·각도 TBD | 안경 센서의 정렬·시야와 고정 상태 실측 |

이전 PNG와 [도면 생성 스크립트](../report/scripts/New-LightsaberFigures.ps1)는 Rev. 0.2의 기록이다. 최신 설계에 맞게 도면 정의를 갱신한 뒤 재생성해야 한다.

### Revision History

| Revision | Date | 변경 내용 |
|---|---|---|
| 0.2 | TBD | 광선검 1개와 PC 가상 상대 구조, MCU 2대 외부 배치, 젤리 색 인식, 내부 음향 장치, FSR 장착면 및 기구 치수 반영. 진동·음향 간섭 검증 계획 수립 |
| 0.3 | 2026-12-03 | Jedi Simulator로 개편. 착용형 MCU2의 거리 감지·LED·진동, 공통 4개 Mode와 SENSE 반응 판정, Bluetooth 초기안, 네 본체와 단일 스트립 설계, 실험 계획 및 이전 도면 갱신 항목 반영 |
