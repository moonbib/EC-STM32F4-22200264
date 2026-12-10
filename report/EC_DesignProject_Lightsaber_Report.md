# EC Design Project: Interactive Lightsaber

Date: TBD  
Author / Partner: TBD  
GitHub Repository: TBD  
Demo Video: TBD

## I. Introduction

### Overview

**Interactive Lightsaber with Virtual Opponent**는 발광 소품 한 개와 STM32F411 보드 두 개, PC 화면으로 구성하는 비접촉 모션 게임이다. 젤리 색을 읽어 칼날에 표시하고, 색을 판정할 수 없으면 RGB(0, 0, 255)를 적용한다. PC의 가상 상대가 제시한 방향과 MPU6050으로 측정한 사용자 동작을 비교한다. 사용자에게 LED, 진동, 음향으로 결과를 전달하고 총 6라운드의 점수를 PC에 표시한다. 두 MCU 보드는 광선검 외부에 배치한다.

![프로젝트 전체 개념도](./img/01_project_overview.png)

| 표기 | 의미 |
|---|---|
| 확정 설계 | 프로젝트의 구조와 Revision 0.2 기준 치수 |
| 초기안 | 구현과 시험을 거쳐 조정할 핀, 제어, 인터페이스 및 동작 조건 |
| 실측 필요 | 실물의 치수, 전기적 특성 또는 센서·시스템 성능을 측정할 항목 |
| TBD | 선정, 측정 결과 또는 구현 상태가 미정인 항목 |

### Requirements

| 항목 | 충족 계획 | 상태 |
|---|---|---|
| MCU 2개 | STM32F411 보드 2개에 광선검 제어와 게임 제어 분담 | 충족 예정 |
| 센서 최소 3개 | FSR 402, MPU6050, TCS34725 | 충족 예정 |
| 아날로그 센서 최소 1개 | FSR 402 분압을 ADC1으로 읽어 파지 판정 | 충족 예정 |
| 디지털 센서 최소 1개 | MPU6050과 TCS34725를 각각 I²C로 읽음 | 충족 예정 |
| 액추에이터 최소 2개 | 기존 진동모터 1개로 라운드 시작을 알리고, 두 번째 독립 구동 액추에이터로 성공·실패를 전달하는 안 | 현재 설계 1개 · 두 번째 추가 예정 |
| 무선 통신 최소 1개 | 보유 모듈을 검토하여 두 MCU 간 링크 구성 | 충족 예정 · 모듈 TBD |
| Timer Interrupt IRQ 최소 1개 | MCU 1의 TIM2 Update IRQ를 1 ms로 설정하는 안 | 충족 예정 |
| System Mode 최소 3개 | 색상 선택, 대기, 게임 진행을 포함한 FSM | 충족 예정 |

강의 양식의 요구사항과 프로젝트 입력 조건을 함께 반영했다. [EC Design Project](https://ykkimhgu.github.io/EC-STM32F4-Book/chapters/ch18-project/01-design-project.html)

#### Hardware

| 부품 | 모델 | 수량 | 인터페이스 / 주요 규격 | 역할과 선정 이유 |
|---|---|---:|---|---|
| MCU | STM32F411 / NUCLEO-F411RE 기준 | 2 | ADC, I²C, USART, TIM, DMA | 센서·출력 제어와 라운드 관리를 독립적으로 실행 |
| 압력 센서 | FSR 402 | 1 | 저항식 2선, 분압 → ADC | 얇고 유연하여 평평한 파지면에 부착 가능. 활성부와 테일 규격 실측 |
| IMU | MPU6050 | 1 | I²C, 3축 가속도 + 3축 각속도 | 파지 상태에서 몸체의 움직임과 방향 특징을 측정. 브레이크아웃 규격 TBD |
| 색 센서 | TCS34725 / Keyestudio KS0407 | 1 | I²C, RGBC. 모듈 문서 기준 3.3–5 V, 감지 거리 3–10 mm | 보조 조명과 Clear 채널로 젤리 색 측정 및 유효성 판정 |
| 진동모터 | PN-VM102 | 1 | 코인형 Ø10 × 2 mm, 공급 자료 기준 DC 3 V, 약 60 mA | 파지부에서 라운드 신호를 전달. 기동 전류와 진동 특성 실측 |
| 두 번째 액추에이터 | 소형 진동모터 후보, 모델 TBD | 1 (추가안) | 별도 PWM 출력 및 DRV8833 B 채널 후보 | 판정 완료 후 성공·실패를 서로 다른 촉각 패턴으로 전달. 구매, 위치 및 고정 방식 TBD |
| 모터 드라이버 | DRV8833 | 1 | PWM 입력, 듀얼 H-브리지. IC의 VM 범위 2.7–10.8 V | 모터 전류를 별도 구동 경로로 공급. 보드 구현과 모터 정격에 맞춰 구동 조건 선정 |
| 버튼 | 기존 BOM 기준 모델 TBD | 1 | 접점 입력, GPIO/EXTI | 점화·시작·종료 입력 후보 |
| LED 스트립 | NEX | 2 | 목표 길이 각 900 mm, 단면 가정 12.8 × 4 mm | 칼날 양면 발광. RGB/RGBW, 전원, 데이터 규격과 절단 피치 TBD |
| MP3 모듈 | DFPlayer Mini / DFR0299 | 1 | UART, MicroSD, SPK1/SPK2 | 손잡이 내부에서 상태에 맞는 단일 음원 재생 |
| 스피커 | SparkFun COM-21311 | 1 | 4 Ω, 2.5 W, Ø28 mm, 두께 약 4 mm 초과 | 손잡이 하단 출력. SPK1/SPK2 직결로 MCU 핀 배정 불필요. 커넥터 포함 높이 실측 |
| 무선 모듈 | 보유 모듈 검토 | TBD | MCU 2 USART1 후보. 종류, 전압, 배선 및 상대편 구성 TBD | 게임 명령과 동작 결과 교환 |
| 표시 장치 | PC | 1 | MCU 2 인터페이스 TBD | 가상 상대, 지시 방향, 라운드와 점수 표시 |
| 조립·전원 | 튜브, 확산재, 지지대, 배선, 전원 | TBD | 소재, 커넥터 및 전원 정격 TBD | 내부 고정과 부하별 전원 공급. 구매 선정은 후속 단계 |

프로젝트 입력에 명시된 부품으로 BOM을 구성했다. 작업 폴더 내 `임베 준비물.xlsx` 검색 결과가 없어 Sheet 1–4 및 기존 버튼 모델은 확인 대기 상태다.

#### Software

| 환경 | 용도 | 상태 |
|---|---|---|
| VS Code, PlatformIO, CMSIS, EC-STM32 | GPIO, ADC, I²C, UART, TIM 등 MCU 구성 | 기존 저장소 기반 |
| PC 애플리케이션 | 화면 표시와 사용자 시작 입력 전달 후보 | 구현과 프로토콜 TBD |
| MATLAB | IMU 시계열, FFT, 필터 전후 비교, 판정 통계 | 시험 계획 |

## II. Problem

### Problem Description

광선검의 몸체 축과 IMU 축을 맞추고, 제한된 응답 시간 안에 사용자의 동작 방향을 판정해야 한다. 파지력과 동작 속도는 사용자마다 다르고, 손잡이 내 진동모터와 스피커는 움직임이 없을 때도 IMU 신호를 바꿀 수 있다. MCU 1은 현장에서 입력과 출력을 제어하며, MCU 2는 화면과 라운드 상태를 조율한다. 광선검은 비접촉 시연에 사용한다.

### System Mode

| 상태 | 입력 및 동작 |
|---|---|
| OFF | 대기. LED, 모터, 음향 비활성 |
| COLOR_SELECTION | 젤리의 RGBC를 측정하고 유효 색 또는 기본 파랑 확정 |
| IGNITION | LED 점화 애니메이션과 점화음 시작 |
| IDLE | Hum 재생. 파지 조건과 게임 시작 입력 대기 |
| GAME_READY | 링크·파지 상태 확인, 라운드 및 점수 초기화 |
| ATTACK_EVENT | 가상 상대 동작과 요구 방향 표시, 촉각 큐 출력 |
| MOTION_DETECTION | IMU 데이터 수집, 저 duty 진동 유지, 방향 비교 |
| SUCCESS | 성공 효과와 점수 1점 반영 |
| FAIL | 실패 또는 응답 시간 초과 효과 |
| GAME_RESULT | 6라운드 기록으로 승패 표시 및 결과음 재생 |
| SHUTDOWN | 종료 효과, 라운드 맥락 정리, 출력 비활성 |

상태와 전이의 구체 조건은 초기안이며, 아래 상태 전이표에서 이벤트 단위로 정의한다.

### MCU Configuration

기존 설정은 NUCLEO-F411RE와 CMSIS를 사용한다. 핀 AF와 DMA 요청은 데이터시트와 RM0383에서 문서상 대조했다. 실제 보드의 파형, 핀 연결 및 동시 동작은 검증 필요다. [PlatformIO 설정](../platformio.ini), [STM32F411 데이터시트](https://www.st.com/resource/en/datasheet/stm32f411re.pdf), [RM0383](https://www.st.com/resource/en/reference_manual/dm00119316-stm32f411xce-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

**MCU 1 — Lightsaber Controller**

| 기능 | 주변장치 | 핀 / AF | 초기 구성 및 검증 |
|---|---|---|---|
| FSR 402 | ADC1_IN0 | PA0 / Analog | 12-bit, 3.3 V 기준 분압 후보, pull 없음. 저항과 ADC 샘플 시간은 소스 임피던스 및 ADC 관측으로 결정 |
| MPU6050 | I2C1 | PB8 SCL, PB9 SDA / AF4 | Open-drain, 100 kHz 시작, 3.3 V 풀업 및 모듈 중복 풀업 확인. AD0에 따라 0x68/0x69 |
| 진동 PWM | TIM4_CH1 | PB6 / AF2 | AF push-pull, PWM mode 1, CCR1로 duty 설정. 주파수와 최소 유지 duty 실측 |
| 두 번째 액추에이터 PWM | TIM4_CH2 후보 | PB7 / AF2 | 추가 진동모터 선택 시 CCR2로 별도 duty 제어. CH1과 PWM 주파수 공유. 보유 보드의 B 채널 노출 여부 확인 |
| 버튼 | GPIO / EXTI7 | PC7 / GPIO | 풀업·GND 접점·하강 에지 후보, SYSCFG EXTI7을 C 포트로 매핑, EXTI9_5_IRQn 및 소프트웨어 디바운스 |
| LED 스트립 | TIM3_CH2 / DMA | PB5 / AF2 | 타이밍형 주소 지정 스트립일 때의 후보. CC2 요청은 DMA1 Stream 5 Channel 5, CCR2에 전송. 버퍼·리셋 구간·전기 레벨·두 스트립 연결법 TBD |
| DFPlayer Mini | USART6 | PA11 TX, PA12 RX / AF8 | 9600 baud, 8N1 초기값. TX/RX 교차, RX 사용 시 IRQ 처리. BUSY 사용과 핀 배정 TBD |
| 무선 모듈 | 인터페이스 TBD | TBD | 보유 모듈 확인 후 후보로 USART1 PA9/PA10 검토. DFPlayer용 USART6와 독립 |
| 시간 기준 | TIM2 Update IRQ | 내부 타이머 | 1 ms. ISR은 tick/이벤트 표시와 UIF 처리, 센서·통신은 메인 루프에서 처리 |

**MCU 2 — Game Controller**

| 기능 | 주변장치 | 핀 / AF | 초기 구성 및 검증 |
|---|---|---|---|
| KS0407 | I2C1 | PB8 SCL, PB9 SDA / AF4 | Open-drain, 100 kHz 시작, 3.3 V 구동 후보, 모듈 풀업 및 7-bit 주소 0x29 검증 |
| 무선 모듈 | USART1 후보 | PA9 TX, PA10 RX / AF7 | AF push-pull, TX/RX 교차. 레벨, baud, 프레임, 흐름 제어 TBD |
| PC | USART2 / ST-LINK Virtual COM Port 후보 | PA2 TX, PA3 RX / AF7 | 보드 브리지와 PC 포트 확인. 프레임 및 baud TBD |
| 게임 시간 | 타이머 또는 tick TBD | 내부 | 라운드 데드라인과 송수신 시각 기록 |

| 검토 대상 | 확인 및 조치 |
|---|---|
| 클록 | 기존 PLL 설정 기준 HCLK 84 MHz, PCLK1 42 MHz, PCLK2 84 MHz 가정. 기본 TIMPRE에서 APB1 타이머 클록 84 MHz이면 TIM2 PSC=83, ARR=999로 1 ms. 초기화 후 실제 레지스터와 주기 확인 |
| 핀 충돌 | MCU 1에서 PB6/PB7을 TIM4에 배정하면 I2C1과 USART1에 이 핀을 중복 배정할 수 없다. I2C1은 PB8/PB9, 무선 USART1 후보는 PA9/PA10이다. PC7은 GPIO로 사용하며 TIM3_CH2는 PB5에만 출력 |
| USB와 UART | PA11/PA12의 MCU USB FS와 USART6는 동시 사용 불가. MCU 2의 PA2/PA3는 ST-LINK VCP 후보이며 솔더 브리지 및 보드 리비전 확인 |
| DMA 자원 | MCU 1의 TIM3_CH2용 DMA1 Stream 5는 I2C1 RX 또는 USART2 RX DMA의 후보 스트림과 겹친다. 초기 구성에서는 LED가 점유하며 다른 DMA 배정은 전체 자원표에서 재검토 |
| 기존 라이브러리 | I²C 핀과 100 kHz 설정 및 UART AF·8N1 재사용 후보. IMU의 다중 바이트 읽기와 설정 레지스터 쓰기 지원 범위 확인. UART 초기화가 RXNE IRQ를 켜므로 핸들러/정책 명시 |
| PWM 및 샘플링 | 기존 PWM 매핑에 PB5/PB6가 있다. LED가 타이밍형이면 일반 μs 단위 PWM 초기화의 분해능, CC2 DMA 트리거와 파형을 별도로 검증. ADC·IMU 이벤트는 초기 TIM2 tick 기반 스케줄링 |

[보드 매뉴얼 UM1724](https://www.st.com/resource/en/user_manual/DM00105823.pdf), [I²C 라이브러리](../include/ecI2C2.c), [UART 라이브러리](../include/ecUART2.c), [PWM 라이브러리](../include/ecPWM2.c), [클록 설정](../include/ecRCC2.c), [TIM2 IRQ 예제](../tutorial/TU_TIM_Interrupt.c)

### Circuit Diagram

![MCU 1 배선도](./img/07_mcu1_circuit.png)

![MCU 2 배선도](./img/08_mcu2_circuit.png)

- FSR 분압 후보는 3.3 V → FSR → PA0 노드 → 기준 저항 → GND다. 파지 시 ADC 값이 높아지는 방향으로 설계하고, 무부하와 파지 분포로 저항 및 임계값을 선정한다.
- I²C는 각 MCU의 독립 버스에서 공통 GND와 3.3 V 신호 풀업을 사용한다. 모듈 VCC와 실제 풀업 레일, 배선 길이에 따른 상승 시간을 확인한다.
- 모터는 DRV8833 AOUT1/AOUT2 사이에 연결한다. AIN1은 PB6 PWM, AIN2는 Low 후보이며 nSLEEP과 VM 배선은 보유 드라이버 보드에 맞춰 확정한다.
- 두 번째 진동모터의 배선 후보는 PB7 PWM → BIN1, BIN2 → Low, BOUT1/BOUT2 → 모터다. 선택할 모터가 기존 모터와 VM을 공유할 수 있는지, 실제 모듈에 B 채널이 노출되는지 확인한다. [STM32F411 데이터시트](https://www.st.com/resource/en/datasheet/stm32f411re.pdf), [DRV8833 데이터시트](https://www.ti.com/lit/ds/symlink/drv8833.pdf)
- LED 데이터 경로, 레벨 변환, 스트립 간 연결과 전원 인입 방식은 제품 확인 후 확정한다. LED·모터·오디오의 피크 전류, 공급 전압 강하 및 접지 귀환 경로를 함께 검증한다.
- DFPlayer의 전원은 5 V 후보이며 MCU 신호 GND와 기준을 공유한다. COM-21311은 SPK1과 SPK2 사이에 연결하고 두 출력 단자 모두 GND와 분리한다.

### Mechanical Design

#### Overall Dimension — Revision 0.2

![전체 외형과 치수](./img/03_lightsaber_dimension.png)

| 항목 | 치수 (mm) | 항목 | 치수 (mm) |
|---|---:|---|---:|
| 전체 길이 | 1170 | 손잡이 길이 | 250 |
| 손잡이 외경 | 38 | 손잡이 내경 | 32 |
| 손잡이 기본 벽 두께 | 3 | 칼날 총 길이 | 960 |
| 칼날 노출 길이 | 920 | 칼날 삽입 길이 | 40 |
| 칼날 외경 | 30 | 칼날 내경 | 26 |
| 칼날 벽 두께 | 2 | | |

전체 길이는 250 + 920 = 1170 mm다. 칼날 총 길이는 920 + 40 = 960 mm다. 손잡이 외경 38 mm는 FSR 돌출부를 제외한 기본 원통 치수다.

#### Hilt Internal Layout

![손잡이 내부 배치](./img/04_hilt_internal_layout.png)

| 손잡이 상단 기준 (mm) | 길이 (mm) | 배치 |
|---|---:|---|
| 0–40 | 40 | 칼날 삽입부 |
| 40–75 | 35 | MPU6050, 중심 55 mm |
| 75–155 | 80 | 파지부, 외부 FSR과 버튼 |
| 155–180 | 25 | PN-VM102, 중심 165 mm |
| 180–215 | 35 | DFPlayer Mini와 MicroSD 접근부 |
| 215–230 | 15 | 배선과 조립 여유 |
| 230–250 | 20 | 내부 스피커와 하단 음향 개구 |

MPU6050을 상단에 고정하고 몸체 좌표축과 정렬한다. 모터는 파지부 하단에 놓고 두 부품 중심 간 축방향 110 mm를 초기 목표로 한다. DFPlayer와 스피커 모두 손잡이 내부에 넣는다. DFPlayer의 헤더, MicroSD 삽입·인출 여유, 스피커 고정링과 커넥터까지 실측해 배치한다. Ø28 mm 스피커와 내경 Ø32 mm의 명목 반경 여유는 2 mm이므로 고정부와 배선 공간을 별도 확인한다. 외부 MCU 케이블의 출구, 고정점과 굽힘 여유를 조립 후 동작 조건에서 점검한다.

두 번째 액추에이터의 위치는 TBD다. 기구 배치도의 165 mm 중심은 기존 진동모터 기준이다. 추가 부품의 실측 치수와 배선 여유를 확보한 뒤 CAD와 IMU 간섭 시험으로 장착 위치를 결정한다.

#### FSR Mounting Surface

![FSR 장착면 상면도와 단면도](./img/05_fsr_mounting.png)

FSR 평면부는 65 × 22 mm, 상단 기준 90–155 mm, 원통 꼭대기 대비 중앙 돌출 1 mm다. 기본 원통 Ø38 mm와 벽 3 mm를 유지하고 외부에 평면을 추가한다. 폭 방향 가장자리를 부드럽게 접속하고 FSR 활성부에 접착·커버가 초기 하중을 주는지 확인한다. 평면 가장자리 두께와 테일 통과 공간은 CAD에서 확인하고, 파지·해제 반복으로 감도 및 테일의 굽힘을 평가한다.

#### Blade Structure

![칼날 단면과 양면 LED](./img/06_blade_cross_section.png)

각 900 mm 목표의 LED 스트립 두 개를 14 × 2 mm 지지대 양면에 배치한다. 스트립 단면 초기값은 12.8 × 4 mm이며, 지지대와 스트립의 명목 적층 두께는 10 mm다. 내경 Ø26 mm에서 확산재, 테이프, 납땜부를 포함한 간섭을 확인한다. 920 mm 노출 구간에서 900 mm 발광부를 적용할 경우 두 길이의 차이는 20 mm이며 끝단·배선의 실제 배분은 절단 피치와 조립 치수 확인 후 정한다. 반투명 폴리카보네이트 튜브와 확산재를 후보로 두고 둥근 끝단 마감, 무게, 조립 접근성 및 발광 균일성을 검토한다.

## III. Algorithm

### Logic Design

초기화에서 출력 비활성화, GPIO/ADC/I²C/UART 설정, IMU 보정과 링크 준비를 수행한다. MCU 1의 tick으로 센서 수집과 입력 처리 시점을 예약한다. 송수신, 효과 재생과 화면 갱신은 이벤트로 처리하여 동작 응답창과 라운드 마감 시각을 유지한다.

| 조건 플래그 | 설정 조건 | 사용처 / 해제 조건 |
|---|---|---|
| BUTTON_EVENT | 디바운스된 버튼 에지 | 점화·시작·종료 입력으로 한 번 소비 |
| GRIP_OK | FSR 상향 임계값·시간 조건 충족 | 시작과 판정에 사용. 하향 임계값 또는 샘플 불량 시 해제 |
| COLOR_VALID | RGBC 품질 검사와 색 분류 통과 | 색 선택에서 사용. 새 측정 때 초기화 |
| COLOR_DONE | 유효 색 선택 또는 색상 측정 시간 만료 | 유효하지 않으면 기본 파랑. 점화 진입 시 소비 |
| LINK_READY | 연결 상태 및 응답 확인 | 게임 시작 허용. 통신 시간 초과 시 해제 |
| ROUND_CMD | 현재 게임과 라운드 ID에 맞는 명령 수신 | 라운드당 한 번 소비 |
| IMU_SAMPLE_DUE | 1 ms tick에서 10 ms 주기 도달 | 데이터 수집 예약. 누락과 실제 시각 기록 |
| MOTION_OK | 응답창 내 요구 방향과 파지 조건 충족 | 해당 라운드 결과에 기록 |
| RESPONSE_TIMEOUT | 응답창 마감 | 미확정 라운드 실패 확정 |
| FEEDBACK_DONE | 효과 완료 또는 효과 타임아웃 | 다음 상태 이동 시 소비 |
| ROUND_SLOT_END | 해당 라운드의 5 s 슬롯 만료 | 다음 라운드 또는 결과 전이 |
| GAME_DONE | 결과가 확정된 라운드 6개 | 결과 표시. 새 게임에서 초기화 |
| STOP_REQUEST | 종료 입력 또는 링크 오류 정책 충족 | SHUTDOWN으로 전이 후 해제 |

### System Architecture

![두 MCU 및 PC 데이터 흐름](./img/02_system_architecture.png)

| 주체 | 담당 |
|---|---|
| MCU 1 | FSR·MPU6050·버튼 처리, 사용자 동작 판정, LED·모터·DFPlayer 제어, 게임 명령 수신과 라운드 결과 전송 |
| MCU 2 | TCS34725 RGBC의 색 판정과 RGB 전달, 가상 상대 이벤트 및 요구 방향 결정, 라운드·점수 관리, MCU 1·PC와 통신 |
| PC | 가상 상대·방향·진행·점수 표시, 시작 입력 전달 후보 |

PC와 MCU 2의 역할 분담과 통신은 초기안이다. MCU 2가 점수의 기준을 유지하며 PC 표시 완료 응답과 MCU 1 명령 전송 순서, 지연 보정 및 타임아웃 정책을 통합 시험에서 결정한다. 메시지는 색상, 라운드 명령, 판정 결과, 상태의 네 유형을 고려한다. 게임 ID와 라운드 ID로 재전송·중복을 식별한다. 초안에서는 슬롯 마감까지 유효한 응답이 없으면 해당 라운드를 통신 시간 초과로 기록하고 0점 처리한다. 링크 상실로 인한 게임 중단 기준, 무선 모듈, 프레임 형식 및 재전송 한도는 TBD다.

### State Diagram

![상태 다이어그램](./img/09_state_diagram.png)

| 현재 상태 | 전이 조건 (초기안) | 다음 상태 / 동작 |
|---|---|---|
| OFF | 기동 입력 | COLOR_SELECTION |
| COLOR_SELECTION | 유효 측정 또는 시간 만료 | IGNITION / 유효 RGB 또는 기본 파랑 확정 |
| IGNITION | 애니메이션과 음향 전이 완료 | IDLE / Hum 시작 |
| IDLE | 시작 이벤트와 파지·링크 조건 충족 | GAME_READY |
| GAME_READY | 게임 및 첫 슬롯 준비 완료 | ATTACK_EVENT |
| ATTACK_EVENT | 방향 표시·명령 처리 및 촉각 큐 시작 | MOTION_DETECTION / 응답창 타이머 시작, 저 duty 적용 |
| MOTION_DETECTION | 응답창 내 유효한 방향 일치 | SUCCESS / MCU 2가 점수 한 번 반영 |
| MOTION_DETECTION | 오방향 확정, 파지 조건 상실 또는 시간 만료 | FAIL / 원인 기록 |
| SUCCESS / FAIL | 슬롯 종료, 남은 라운드 있음 | ATTACK_EVENT / 다음 라운드 시작 |
| SUCCESS / FAIL | 최종 슬롯 종료, 6개 결과 확정 | GAME_RESULT / 승패 표시 |
| GAME_RESULT | 결과 효과 종료 또는 종료 입력 | SHUTDOWN |
| 활성 상태 | 종료 요청 / 링크 상실 정책 충족 | SHUTDOWN / 이탈 처리 |
| SHUTDOWN | 종료 효과 완료 또는 타임아웃 | OFF |

### Game Algorithm

![게임 전체 순서도](./img/10_game_flowchart.png)

색상 선택 시 젤리를 일정 거리와 조명에서 측정한다. Clear 채널의 너무 낮거나 포화된 값과 불안정한 반복값을 걸러낸 후 측정한 RGB 비율을 기준색과 비교한다. 임계값과 기준색 표는 실물로 캘리브레이션한다. MCU 2가 판정한 RGB 또는 기본 파랑을 MCU 1에 보내고 두 스트립에 같은 색을 적용한다.

| 타이밍 매개변수 | 초기값 | 정의 |
|---|---:|---|
| 라운드 수 | 6 | 시작 입력과 준비 완료 후 진행 |
| 전체 게임 | 30 s | 6 × 5 s 슬롯. 점화·결과 연출 시간은 별도 |
| 라운드 길이 | 5 s | 공격 이벤트, 응답, 결과 효과 및 남는 대기 시간 포함 |
| 응답창 | 1 s | MCU 1의 판정 시작 기준. PC 표시와의 차이 실측 |
| IMU 샘플 주기 | 10 ms | 일반 게임의 100 Hz 목표. 약 100개 샘플/응답창 |
| 타이머 인터럽트 | 1 ms | MCU 1의 스케줄링 기준 |
| 승리 조건 | 4회 이상 성공 | 성공에 1점, 실패에 0점. 0–3회 성공이면 패배 |

![타이밍과 진동 듀티 개념도](./img/14_timing_diagram.png)

슬롯 경계에 맞춰 라운드를 실행한다. 방향 큐와 화면 이벤트가 발생하면 MCU 1이 진동을 시작하고, 판정 중에는 낮은 비영(非零) duty를 유지한다. 판정이 끝나면 동작 효과에 맞춰 정상 세기를 복원한다. 처리 시간과 통신 지연의 삽입 위치는 초기안이며, 시험에서 1 s 응답창과 5 s 슬롯 예산을 함께 확인한다.

추가안에서는 첫 번째 모터가 시작 신호를 담당하고 두 번째 모터는 판정 완료 후에만 결과 패턴을 출력한다. 두 번째 모터의 효과가 다음 응답창에 들어가지 않도록 슬롯 내 종료 시점을 제한한다. 패턴 길이와 세기는 촉각 구분 및 잔류 진동 시험으로 정한다.

### Motion Detection

1. 정지 상태에서 가속도 기준값·중력 방향과 각속도 바이어스를 기록하고, 보드 좌표를 손잡이 기준 좌표로 매핑한다.
2. 각 샘플에 시각과 파지 상태를 붙인다. 응답창에서 오프셋 보정과 필터를 적용하고, 지배적인 회전축·부호 및 연속 샘플 조건으로 방향을 분류하는 안을 검토한다.
3. 게임에서 정의한 목표 방향과 분류 결과를 비교하여 일치, 오방향, 무응답, 파지 해제 등을 기록한다. 축·부호, 동작 임계값 및 최소 지속 시간은 사용자 시험으로 정한다. 6축 IMU는 짧은 응답창에서의 상대 움직임을 판정하는 데 사용한다.

![진동 전달 경로와 110 mm 이격](./img/11_vibration_interference.png)

MPU6050을 강하게 고정하고 모터·스피커 고정부의 진동 전달을 실제 조립체에서 확인한다. 110 mm는 출발점이며 재질과 고정 방식에 따른 구조 전달 및 공진은 별도로 평가한다. 위치 변경이나 방진 구조는 동일 입력 조건의 비교 시험으로 정한다. 정상 duty에서 이미 모터가 회전 중인 상태를 기준으로 duty를 낮추고, 실측한 회전 유지 한계와 파지 체감 사이에서 값을 결정한다.

### Digital LPF

![MPU6050 내부 필터와 MCU 소프트웨어 필터](./img/12_digital_lpf.png)

초기 검토 대상은 샘플링된 각 센서 축에 적용하는 1차 소프트웨어 저역통과필터다.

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

MPU6050 내부 DLPF는 센서 출력에 적용되며 CONFIG의 DLPF_CFG에 따라 대역폭·지연과 샘플 분주 기준이 달라진다. STM32 소프트웨어 LPF는 수신 완료된 샘플을 처리한다. 낮은 차단 주파수는 진동 감쇠를 늘리지만 위상 지연과 방향 판정 지연을 키울 수 있다. FFT를 확보한 뒤 실제 동작 대역을 기준으로 차단 주파수 후보를 선정하고, 첫 샘플로 필터를 초기화하여 시작 과도 현상을 줄인다. 센서 읽기 전에 접혀 들어온 주파수 성분은 소프트웨어 LPF로 복원할 수 없으므로 내부 대역폭과 샘플 레이트를 함께 검토한다. [MPU6050 레지스터 맵](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)

### Sound Control

![DFPlayer와 스피커 연결 및 재생 정책](./img/13_sound_system.png)

| 시점 | 재생 음원 / 정책 |
|---|---|
| IGNITION | Ignition Sound → 완료 후 Idle Hum |
| IDLE 및 라운드 대기 | Idle Hum Sound 반복 |
| SUCCESS / FAIL | Hum 중단 → Success Sound / Fail Sound → 다음 라운드 대기 시 Hum 복귀 |
| GAME_RESULT | Victory Sound / Defeat Sound 1회 |
| SHUTDOWN | Shutdown Sound 후 재생 정지 |

DFPlayer는 한 번에 한 트랙을 재생하므로 상태 전환 때 Hum과 효과음을 교대한다. MicroSD 파일 순서와 명령 매핑을 고정하고, 재생 완료는 UART 상태 또는 BUSY 후보 핀으로 확인한다. LED 시각과 UART 발행 시각, 실제 음향 시작 시각을 기록해 지연을 비교하고 동기화 허용 범위를 정한다.

스피커는 모듈의 SPK1/SPK2 차동 출력에 직접 연결한다. 음량 명령의 숫자만으로 전력을 판정할 수 없으므로, 최악 음원과 공급 전압에서 4 Ω 시험 부하 양단의 오디오 대역 차동 RMS를 측정한다. 저항성 시험 부하에서 2.5 W의 기준은 약 3.16 V RMS다. 실제 스피커의 임피던스와 발열·음질도 확인한 뒤 음량 상한을 정한다. 동시 LED·모터·음향 부하에서 공급 전압 강하와 리셋 여부, 스피커 장착 상태의 IMU 간섭도 확인한다. [DFRobot DFR0299](https://wiki.dfrobot.com/dfr0299), [SparkFun COM-21311](https://www.sparkfun.com/thin-speaker-4-ohm-2-5w-28mm.html)

### Code

광선검 MCU 1·MCU 2 및 PC 앱 소스는 작업 폴더 검색 기준 TBD다. 참고 구현은 별도 프로젝트 및 실습의 코드다. [SmartHome USART6 사용 예](../project1/EC2026_SmartHome.c), [TIM2 인터럽트 예제](../tutorial/TU_TIM_Interrupt.c), [EXTI 초기화](../include/ecEXTI2.c), [ADC 라이브러리](../include/ecADC2.c)

## IV. Results and Demo

### Experimental Plan

조립 후 부품 단위, 기구, 통합 순으로 시험한다. 시험 버전, 조립 상태, 전원 조건, 모터 duty, 스피커 재생 트랙·음량 및 원시 데이터 경로를 기록한다. 아래 표의 성공 기준은 시험 계획이며 수치 기준 TBD 항목은 시험 착수 전에 결정한다.

| 실험 | Motor | Speaker | Motion |
|---|---|---|---|
| A | OFF | OFF | 정지 |
| B | ON | OFF | 정지 |
| C | OFF | ON | 정지 |
| D | ON | ON | 정지 |
| E | OFF | OFF | 사용자 동작 |
| F | ON | ON | 사용자 동작 |
| G | Reduced PWM | ON | 사용자 동작 |

- A–D는 동일한 고정과 자세에서 설정을 바꾸어 정지 기준 및 진동 기여분을 비교한다. E–G는 동일한 지정 동작과 무동작 구간을 반복하고 실제 동작을 영상 또는 독립 이벤트 로그로 라벨링한다. G는 모터 촉각 인지도 함께 기록한다.
- MATLAB에 센서 6축, 샘플 시각, 모터 duty 및 재생 상태를 읽는다. 실제 샘플 간격과 누락을 확인하고, 시간 영역과 평균 제거 후 축별 RMS를 비교한다. 동일한 유효 구간 길이에 Hann 창을 적용하고 창 보정과 단측 스펙트럼 스케일을 기록해 FFT의 피크와 지배 주파수를 찾는다. 분해능은 $f_s/N$이다. 정지 조건의 RMS와 움직임 구간의 방향 특징을 따로 계산한다.
- 게임의 100 Hz 샘플링은 Nyquist 주파수 50 Hz다. 진동 실험은 별도 고속 로깅으로 구성한다. 센서 대역폭 및 데이터 전송량을 확인해 분석하려는 최고 주파수의 두 배보다 여유 있게 설정하고, 다운샘플링 전 대역을 제한한다. MPU6050 가속도 신규 샘플은 최대 1 kHz이므로 더 높은 레지스터 읽기 속도만으로 대역을 넓힐 수 없다. 초과 대역이 필요하면 별도 계측기 사용을 검토한다. [MPU6050 레지스터 맵](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)
- 같은 원시 로그를 소프트웨어 LPF 없이 처리한 결과와 후보 차단 주파수별 결과를 비교한다. 내부 DLPF 영향은 동일 조건으로 다시 취득해 평가한다. 비교 지표는 축별 RMS와 스펙트럼 피크, 정답 방향 분류율, 무동작 응답창 오탐률, 동작 시작부터 판정까지의 지연이다. 1 s 응답창 내 분류 성능과 촉각 인지를 함께 확인한다.

### Component Test

| Component | Test Item | Method | Success Criteria | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| FSR | Grip Detection | 무부하/파지 반복, ADC 분포 기록 | 파지/해제 구분, 히스테리시스 경계 안정 | TBD | TBD |
| MPU6050 | Calibration | 정지 및 축 정렬 자세에서 오프셋 수집 | 보정 후 바이어스와 축 오차 허용값 TBD 이내 | TBD | TBD |
| MPU6050 | Motion Direction Detection | 사용자별 라벨링 동작으로 방향 비교 | 목표 정확도 TBD, 응답창 내 판정 | TBD | TBD |
| KS0407 | Color Recognition | 거리·조명·젤리 조건별 반복 | 분류 정확도 목표 TBD 충족 | TBD | TBD |
| KS0407 / LED | Default Blue Color | 저신호·색 판정 실패 유도 | 양면에 RGB(0, 0, 255) 적용 | TBD | TBD |
| LED | Color Representation | 기준 색 명령과 양면 출력 관찰 | 명령 색 식별과 채널 순서 일치 | TBD | TBD |
| LED | Lighting Animation | 점화/종료 프레임 및 전송 파형 기록 | 양면에서 순서 일치, 타이밍 규격 충족 | TBD | TBD |
| DRV8833 | Motor PWM Control | PB6 파형과 출력 duty 비교 | 명령 duty에 따라 가변, 허용오차 TBD | TBD | TBD |
| PN-VM102 | Vibration Feedback | 정상·저 duty 촉각 및 회전 확인 | 두 조건에서 정의된 촉각과 저 duty 회전 유지 | TBD | TBD |
| 두 번째 액추에이터 | Independent Output | 두 PWM 채널을 각각 구동하고 구동 전류와 촉각 패턴 확인 | 시작과 결과 패턴 구분, 선택된 채널만 동작 | TBD | TBD |
| 버튼 | Push Button and EXTI | 단·연속 입력, 바운스 파형 기록 | 유효 입력당 이벤트 한 번 | TBD | TBD |
| DFPlayer | UART Communication | 명령 및 상태 응답 캡처 | 대상 트랙 제어와 통신 포맷 일치 | TBD | TBD |
| DFPlayer | Sound Playback | Hum 반복, 효과 전환, Hum 복귀 | 트랙 순서 일치, 지연 기준 TBD | TBD | TBD |
| COM-21311 | Speaker Sound Quality | 음량 변화, 최대 트랙 및 차동 RMS 측정 | 청취 기준 TBD 충족, 정격 2.5 W 준수 | TBD | TBD |

### Integration Test

| Component | Test Item | Method | Success Criteria | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| MCU 1 / MCU 2 | MCU Communication | 정상 송수신, 유실·중복·지연 주입 | 현재 라운드만 점수 반영, 오류 상태 기록 | TBD | TBD |
| MCU 1 | Timer Interrupt | ISR 시각 또는 GPIO 파형 기록 | 1 ms 주기 및 지터 기준 TBD 충족 | TBD | TBD |
| IMU / 모터 | Motion under Motor Vibration | 정상·저 duty 동작과 정지 데이터 비교 | 판정 성능 및 촉각 목표 TBD 충족 | TBD | TBD |
| 두 번째 액추에이터 / IMU | Feedback Timing and Residual Vibration | 결과 효과 전후의 PWM·IMU 로그를 다음 응답창까지 비교 | 결과 패턴이 응답창과 겹치지 않으며, 다음 라운드 오탐률 기준 TBD 충족 | TBD | TBD |
| IMU / 스피커 | Motion during Sound Playback | 음원별 정지 및 라벨링 동작 비교 | 동작 정확도·오탐률 목표 TBD 충족 | TBD | TBD |
| MCU 1 | Digital LPF Performance | 동일 원시 로그의 전후 지표와 지연 비교 | 진동 억제 목표 TBD 및 1 s 응답창 충족 | TBD | TBD |
| LED / 음향 | LED and Sound Synchronization | 광출력·마이크·명령 시각 동시 기록 | 출력 시간차 기준 TBD 충족 | TBD | TBD |
| 전원 | Power Supply Stability | 최대 밝기·진동·재생 동시 시험 | 각 레일 허용 범위 내 유지, 리셋 0회 | TBD | TBD |
| MCU 2 / PC | Virtual Opponent Interaction | 화면 방향과 MCU 1 명령 로그 비교 | 라운드·지시 방향·결과가 일치 | TBD | TBD |
| 전체 | Six-round Game Operation | 정상 1게임과 종료·오류 시나리오 기록 | 정상 게임 6회, 목표 30 s, 응답창 1 s | TBD | TBD |
| MCU 2 / PC | Final Score Calculation | 0·3·4·6점과 중복 결과 입력 | 4점부터 승리, 각 라운드 최대 1점 | TBD | TBD |

### Mechanical Test

| Component | Test Item | Method | Success Criteria | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| 전체 부품 | Component Dimension Measurement | 캘리퍼로 보드·커넥터·배선 포함 실측 | CAD 기준 및 공차 TBD에 적합 | TBD | TBD |
| 손잡이 | Hilt Grip Comfort | 여러 손 크기의 파지와 반복 동작 | 파지 유지 및 체감 기준 TBD 충족 | TBD | TBD |
| FSR | FSR Mounting Surface | 평면·모서리 및 무부하 ADC 점검 | 초기 압력 영향이 목표 TBD 이내, 테일 안정 | TBD | TBD |
| 칼날 | Blade Assembly | 삽입과 LED·지지대 조립 확인 | 40 mm 삽입 및 양면 조립 가능, 배선 간섭 없음 | TBD | TBD |
| 내부 부품 | Component Mounting | 축 정렬 및 고정점 육안·치수 점검 | 55/165 mm 중심과 이격 목표 확인 | TBD | TBD |
| DFPlayer | MicroSD Accessibility | 조립 상태에서 전원을 끄고 삽입·인출 | 카드 접근 및 반복 인출 가능 | TBD | TBD |
| 스피커 | Sound Vent | 장착 전후 음량·잡음 측정 | 개구 확보, 음질과 음량 기준 TBD 충족 | TBD | TBD |
| 배선 | Cable Routing | 손잡이 이동 범위에서 당김·걸림 관찰 | 동작 범위 내 걸림·접촉 불량 없음 | TBD | TBD |
| 전체 | Weight and Center of Mass | 저울 및 균형점으로 질량·축 위치 측정 | 목표 질량·균형 기준 TBD 충족 | TBD | TBD |
| 내부 부품 | Stability during Non-contact Motion | 지정 동작 반복 전후 고정과 기능 점검 | 고정 위치 유지, 기능 중단 없음 | TBD | TBD |

### Results

| 기록 항목 | 입력 양식 |
|---|---|
| 제작 사진, 펌웨어 리비전, 실험 일자 | TBD |
| 실험 로그·MATLAB 결과 파일·검증표 | TBD |
| 시연 영상 및 시연 기록 | TBD |
| 시연 순서 | 젤리 색 선택과 파랑 대체 → 점화 → 화면 연동 6라운드 → 최종 결과 → 종료 |

### Analyze Your Results

| 평가 지표 | 집계 기준 | 결과 |
|---|---|---|
| 방향 판정 정확도 | 정답 방향을 판정한 시도 수 / 라벨링된 전체 유효 동작 시도 수 | TBD |
| 오탐률 | 동작으로 판정된 무동작 창 수 / 전체 무동작 창 수 | TBD |
| 잡음·스펙트럼 | A–D의 축별 평균 제거 RMS, 지배 주파수, F/G 및 필터 전후 변화 | TBD |
| 응답 지연 | 동작 시작부터 판정까지, 화면 표시부터 MCU 1 응답창 개시까지 각각 기록 | TBD |
| 라운드·출력 일치 | 화면·MCU 이벤트 순서, 중복 반영 횟수, LED/음향 시간차 | TBD |

## V. Reference

1. 보고서 구조, 기능 요구사항과 시연 기준. [Young-Keun Kim, EC Design Project](https://ykkimhgu.github.io/EC-STM32F4-Book/chapters/ch18-project/01-design-project.html)
2. 핀 정의, AF, ADC, DMA, 타이머·USART·I²C, 보드 커넥터 및 VCP. [ST STM32F411 데이터시트](https://www.st.com/resource/en/datasheet/stm32f411re.pdf), [ST RM0383](https://www.st.com/resource/en/reference_manual/dm00119316-stm32f411xce-advanced-armbased-32bit-mcus-stmicroelectronics.pdf), [ST UM1724](https://www.st.com/resource/en/user_manual/DM00105823.pdf)
3. 압력에 따른 FSR 저항과 제품군. [Interlink Electronics FSR 400 Series](https://www.interlinkelectronics.com/fsr-400-series)
4. IMU 출력, DLPF 및 샘플 분주. [TDK InvenSense MPU6050 제품 사양](https://invensense.tdk.com/wp-www.invensense.com/wp-content/uploads/2015/02/MPU-6000-Datasheet1.pdf), [MPU6050 레지스터 맵](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)
5. 색상 센서 모듈 전원, 거리 및 인터페이스. [Keyestudio KS0407](https://wiki.keyestudio.com/KS0407_Keyestudio_TCS34725_Color_Sensor)
6. 모터 규격과 PWM 입력 동작. [디바이스마트 PN-VM102](https://www.devicemart.co.kr/goods/view_contents?no=1312914&setMode=pc&zoom=1), [TI DRV8833](https://www.ti.com/product/DRV8833)
7. UART, 트랙 제어, 직접 구동 단자와 스피커 정격. [DFRobot DFR0299](https://wiki.dfrobot.com/dfr0299), [SparkFun COM-21311](https://www.sparkfun.com/thin-speaker-4-ohm-2-5w-28mm.html)

## Appendix

### Troubleshooting

| 관찰 증상 | 진단 순서 | 상태 |
|---|---|---|
| 색상 인식 실패가 잦음 | I²C ACK → 조명·거리 → Clear 포화/저신호 → 센서 기준색 | 점검 계획 |
| 정지 중 동작 이벤트 | 모터·음향 조합별 A–D → 축별 FFT → 고정 상태 → 필터 후보와 판정 임계값 | 점검 계획 |
| 모터 저 duty에서 촉각 소실 | 기동 후 유지 duty 파형 → 공급 전압 → 모터 고정·실제 체감 | 점검 계획 |
| 효과음 후 Hum 미복귀 | 트랙 번호 → UART 응답·BUSY → 완료/타임아웃 이벤트 → 상태 전이 | 점검 계획 |
| 강한 출력에서 MCU 재시작 | 동시 부하 전류 → 레일 변동 → 전원·접지 경로 → 커넥터 접촉 | 점검 계획 |
| 화면과 동작 판정 불일치 | 방향 ID와 라운드 ID → 화면 시각과 수신 시각 → 응답창 마감 → 중복 결과 | 점검 계획 |

### Unresolved Technical Issues

- [ ] 두 번째 액추에이터 모델·설치 위치 선정 및 DRV8833 B 채널·전원 여유 검증

- [ ] 실제 부품 치수 및 커넥터 포함 규격 확인
- [ ] CAD 내부 배치 검증
- [ ] FSR 돌출부의 파지감 확인
- [ ] MPU6050과 진동모터 이격 거리 검증
- [ ] Vibration Motor 주파수 특성 측정
- [ ] Speaker 진동 특성 측정
- [ ] Digital LPF Cut-off Frequency 선정
- [ ] Motion Detection Algorithm 검증
- [ ] MPU6050 Sampling Frequency 결정
- [ ] NEX LED Strip 실제 RGB/RGBW 사양 확인
- [ ] LED Strip 절단 가능 위치 확인
- [ ] LED 발광 균일성 확인
- [ ] DFPlayer Hum 및 효과음 전환 검증
- [ ] MCU Peripheral 및 Pin 충돌 확인
- [ ] 전원 공급 안정성 검증
- [ ] 무선 통신 방식 최종 확정
- [ ] PC 및 MCU 2의 인터페이스 확정
- [ ] 전체 시스템 통합 검증
- [ ] 기존 BOM과 Test & Validation 시트 대조

### CAD Design Parameters

| 변수 | 값 (mm) | 기준 / 검토 |
|---|---|---|
| Hilt L / OD / ID / wall | 250 / 38 / 32 / 3 | 상단 기준 축 방향 0–250, 돌출부 제외 |
| Blade L / exposed / insertion | 960 / 920 / 40 | 칼날 삽입부 0–40 |
| Blade OD / ID / wall | 30 / 26 / 2 | 확산재 및 끝단 마감 여유 실측 |
| MPU6050 x / Motor x / Δx | 55 / 165 / 110 | 장착 중심 위치 목표 |
| FSR x-start / x-end / W / h | 90 / 155 / 22 / 1 | 평면 길이 65, 높이 기준은 원통 상단 |
| LED L / W / T × 2 | 900 / 12.8 / 4 | 제품 확인 필요 |
| Support W / T | 14 / 2 | LED 양쪽 부착 |
| DFPlayer zone / Speaker zone | 180–215 / 230–250 | 내부 배치. MicroSD, 고정부 및 배선 실측 |

도면 재생성은 Windows PowerShell에서 `powershell -ExecutionPolicy Bypass -File report/scripts/New-LightsaberFigures.ps1`로 실행한다. 스크립트가 위치한 보고서 폴더에 300 dpi PNG를 저장한다. [도면 생성 스크립트](./scripts/New-LightsaberFigures.ps1)

### Revision History

| Revision | Date | 변경 내용 |
|---|---|---|
| 0.2 | TBD | 광선검 1개와 PC 가상 상대 구조, MCU 2대 외부 배치, 젤리 색 인식, 내부 음향 장치, FSR 장착면 및 기구 치수 반영. 진동·음향 간섭 검증 계획 수립 |
