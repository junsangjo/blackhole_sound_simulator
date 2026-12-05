# Blackhole Time and Sound Simulator

먼 거리에서 블랙홀로 떨어지며, 시간이 느려지는 정도를 **숫자**와 **소리**로 확인해보는 시뮬레이터이다.

![실제 러닝](image/playing.png)

---

## Overview

이 프로젝트는 블랙홀로 떨어지는 우주비행사의 시점을 따라가며, 중심에 가까워질수록 현실 시간에 비해 얼마나 느리게 흐르는지를 확인한다.

더 나아가 청각을 더해, 숫자와 그래픽으로만 전달되던 물리 현상을 소리로 직접 확인하게 함으로써, 사용자가 새로운 시선과 감각에서 프로젝트를 즐기고 블랙홀에 자연스럽게 관심을 가질 수 있도록 했다.

---

## What is a Black Hole?

물체를 위로 던지면 중력 때문에 다시 떨어진다. 그렇다면 물체를 중력보다 빠르게 던지면 중력을 벗어나 돌아오지 않게 된다. 이때에 벗어나는 데 필요한 속도를 탈출속도라고 한다.

이 원리에 따라 빛의 속도가 블랙홀의 탈출속도보다 낮아지면 빛은 블랙홀을 벗어나지 못하게 된다. 빛의 속도와 탈출속도가 같아지는 지점이 경계이고, 중심에서 이 경계까지의 거리가 슈바르츠실트 반지름이다.

상대성이론에서 중력은 힘이 아니라 질량이 시공간을 휘게 만드는 것이라고 정의한다. 중심에 가까이 갈수록 탈출속도는 커지고, 중력으로 인해 시간은 느리게 흘러간다.

**Reference: Wikipedia**

> 블랙홀이란 강력한 밀도와 중력으로 전자기 복사, 빛을 포함한 그 무엇도 빠져나올 수 없는 시공간 영역을 말한다.
> 일반 상대성이론은 충분히 밀집된 질량이 시공을 뒤틀어 블랙홀을 형성할 수 있음을 예측한다. 블랙홀로부터의 탈출이 불가능해지는 경계를 사건의 지평선(event horizon)이라고 한다.

![블랙홀 종류](image/impression_black_hole.jpg)

이 프로젝트는 **항성질량 블랙홀**이며, 회전하지 않는 **슈바르츠실트 블랙홀**을 기준으로 하였다.

---

## Units

### Constants

| 코드 | 뜻 |
|---|---|
| `fixed::G` | 만유인력 상수 (m³/(kg·s²)) |
| `fixed::c` | 빛의 속도 (m/s) |
| `fixed::M_SUN` | 태양 질량 (kg) |
| `set_mass` | 블랙홀 질량 (입력은 태양질량의 배수, 7.8) |
| `fixed::Km` | 킬로미터 변환 (m → km) |

### Falling Spacecraft

| 코드 | 뜻 |
|---|---|
| `r_` | 중심에서의 거리 |
| `st_d` | 시작 거리 |
| `v_`| 반지름 방향 속도 |
| `a` | 가속도 |
| `pi_` | 회전한 각도 |
| `L` | 각운동량 |
| `E_` | 에너지 |
| `tau_` | 고유시간 |
| `rate()` | 시간 지연율 |

---

## Key Formula

### 1. 슈바르츠실트 반지름

![슈바르츠실트 반지름](<image/Schwarzschild radius.png>)

![가시화](image/Black_hole_details.svg)

블랙홀 중심에서 사건의 지평선까지의 반지름이다. 시뮬레이터의 대부분의 거리를 슈바르츠실트 반지름을 기준으로 구한다. 프로젝트의 **key** 공식이다.

### 2. 낙하가속도

![낙하가속도](<image/falling acceleration.png>)

낙하가속도는 3개의 항으로 나누어 설명하면

* **1항**: 중심으로 끌어당기는 블랙홀 중력
* **2항**: 원의 바깥쪽으로 밀어내는 원심력
* **3항**: 상대성이론에 의한 보정

우주비행사가 변기에 물 내려가듯 빨려 들어간다고 생각하면 된다.

### 3. 시간 지연율

![시간 지연율](image/time_late.png)

시간 지연율은 `고유시간 / 멀리서 바라보는 시간`으로 생각하면 이해하기 쉽다.

* **1에 가까울수록**: 두 시간이 같아진다. 블랙홀에서 멀다는 뜻이다.
* **0에 가까울수록**: 우주비행사의 시계가 멈춘 것처럼 보인다. 사건의 지평선에 가깝다는 뜻이다.

---

## Slow Sound

노래의 재생 속도를 시간 지연율에 맞춘다.

```cpp
SetMusicPitch(sound, (float)max(0.01, move.rate()));
```

* 시간 지연율이 낮아질수록 노래의 속도는 느려지고, 속도가 느려지면 음도 같이 낮아진다.
* 시간이 느려지면 소리의 진동도 같은 비율로 줄어든다. 빛이 중력 안에서 붉어지는 중력 적색편이와 유사하다고 이해하면 쉽다.
* 소리 장치가 속도 0을 받지 못해서 최소값을 0.01로 두었다.

---

## File Structure

| 파일 | 역할 |
|---|---|
| `main/data.hpp` | 코드 전체에서 쓰는 물리 상수와 단위 정의 |
| `main/blackhole_set.cpp` | 슈바르츠실트 반지름, 낙하함수 등 대부분의 함수가 포함 |
| `randering/blackhole.fs` | 블랙홀을 화면에 그리는 셰이더 |
| `main/main.cpp` | 메인파일로써 프로그램 출력 |
| `audio/` | 음원 저장파일 |

---

## How to Run

### 준비

C++17 컴파일러와 [raylib](https://www.raylib.com/)이 필요하다.

* **macOS**: `brew install raylib`
* **Windows**: raylib과 컴파일러(w64devkit 또는 MSYS2)를 설치한다.

### 빌드와 실행

**macOS**

```bash
cd main
clang++ -std=c++17 main.cpp -o main -I/opt/homebrew/include -L/opt/homebrew/lib -lraylib
./main
```

**Windows**

```bash
cd main
g++ -std=c++17 main.cpp -o main.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./main.exe
```

셰이더, 노래, 글꼴을 실행 파일이 있는 `main` 폴더 기준(`../randering`, `../audio`, `../font`)으로 불러오므로 폴더 구조를 바꾸지 않아야 한다.

### 조작

| 키 | 동작 |
|---|---|
| `Space` | 시작 / 일시정지 |
| `R` | 처음부터 다시 |

### 화면 설명

| 위치 | 표시 |
|---|---|
| 오른쪽 위 큰 숫자 | 시간 지연율 (1이면 평소, 0에 가까울수록 느림) |
| 그 아래 km | 블랙홀 중심까지의 거리 |

### 설정 바꾸기

`main.cpp`의 코드 값을 바꾸고 다시 빌드한다.

```cpp
const double b_ms   = 7.8;    // 블랙홀 질량 (태양질량의 배수)
const double st_d   = 8.0;    // 시작 거리 (r_s의 배수)
const double L      = 1.2;    // 각운동량. 0이면 곧장 낙하, 약 1.83 이하만 지평선에 닿음
const double during = 28.0;   // 재생 시간(초)
```
- 블랙홀 질량(7.8)은 실제로 관측된 항성질량 블랙홀들의 질량을 평균 낸 값으로 임의로 정했으며, 이 부분을 바꾸면 다른 블랙홀이 될 것이다.

### 노래 바꾸기

`audio` 폴더에 원하는 노래를 추가한 뒤, `main.cpp`의 `audio/` 경로를 그 파일로 바꾸면 된다.

- 기본으로 들어 있는 소리는 NASA가 공개한 페르세우스 은하단 블랙홀의 소리이다. 원하는 음원을 `audio` 폴더에 넣고 다시 빌드하면 더 생동감 있게 즐길 수 있다.

---

## Future Work

### Kerr 블랙홀 업그레이드

Kerr(회전하는) 블랙홀을 구현하고 싶었으나 내용이 방대해서, 현재 실제 구현 가능한 슈바르츠실트 블랙홀을 구현했다. 수학과 물리를 더 공부한 뒤 Kerr 블랙홀로 업그레이드할 것이다.

### AI 활용

쉐이더 부분과 블랙홀 학습 부분에서는 AI의 도움을 많이 받았다. 다음 작업에는 쉐이더 부분과 각도 계산을 통한 카메라 시점도 스스로 학습하며 완벽한 프로젝트를 만들어 보고싶다.

---

## Reference

* Github - Gargantua: <https://github.com/INedelcu/Gargantua>
* Github - tff345 and rossning92: <https://github.com/rossning92/Blackhole>

* Wikipedia: <https://ko.wikipedia.org/wiki/%EB%B8%94%EB%9E%99%ED%99%80>
* raylib: <https://www.raylib.com/>
* NASA: <https://www.nasa.gov/>
* Claude (AI): <https://claude.ai>
