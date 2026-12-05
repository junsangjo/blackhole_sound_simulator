#include <algorithm>
#include "blackhole_set.cpp"
#include "raylib.h"
using namespace std;

int main() {
    const int W = 1000, H = 560;
    InitWindow(W, H, "Black hole fall simulator");
    InitAudioDevice();
    SetTargetFPS(60);

    // 블랙홀을 쉐이더 불러오기
    Shader bh_shader = LoadShader(0, TextFormat("%s../randering/blackhole.fs", GetApplicationDirectory()));
    int loc_res  = GetShaderLocation(bh_shader, "uRes");
    int loc_r    = GetShaderLocation(bh_shader, "uR");
    int loc_el   = GetShaderLocation(bh_shader, "uEl");
    int loc_time = GetShaderLocation(bh_shader, "uTime");
    int loc_yaw  = GetShaderLocation(bh_shader, "uYaw");
    int loc_phi  = GetShaderLocation(bh_shader, "uPhi");

    // 소리 파일 불러오기 (여기 부분에 노래 다운 받으면 업데이트 가능../audio/blackhole.wav)
    Music sound = LoadMusicStream(TextFormat("%s../audio/ Black Hole Sonification Perseus_NASA.mp3", GetApplicationDirectory()));
    sound.looping = true;
    Font font = LoadFontEx(TextFormat("%s../font/Montserrat/static/Montserrat-Light.ttf", GetApplicationDirectory()), 64, 0, 0);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);   // 글자 가장자리를 부드럽게
    //여기까지가 화면출력 준비
    
    // 돌아가는 기본 수식
    const double b_ms  = 7.8;   // 블랙홀 질량
    const double st_d = 8.0;    // 시작 거리 (r_s 의 배수)
    const double L        = 1.2;     // 각운동량
    const double during = 28.0;    // 재생 시간(초)

    schwarzschild_blackhole bh(b_ms);
    double rs_km  = bh.event_horizon() / fixed::Km;   // r_s (km)
    falling astro(st_d, L);
    while(!astro.horizon() && astro.tau() < 400.0){
        astro.step(0.001);
    }
    double fall_t = astro.tau();
    double speed     = fall_t / during;

    falling move(st_d, L);
    bool playing = false;   //시작버튼
    bool started = false;   //시작되었는지

    //프레임마다 반복
    while(!WindowShouldClose()){
        if(IsKeyPressed(KEY_SPACE)){
            playing = !playing;
            if(!started){       // 시작하면 노래 틈
                PlayMusicStream(sound);
                started = true;
            }
            else if(playing)
                ResumeMusicStream(sound);       //정지 후 다시 시작
            else 
                PauseMusicStream(sound);   //정지
        }

        if(IsKeyPressed(KEY_R)){      //restart
            move = falling(st_d, L); 
            playing = false; StopMusicStream(sound);
            started = false;
        }

        // 움직임마다 갱신
        if(playing){
            double left = speed * GetFrameTime();       //한스텝마다의 프레임 
            while(left > 0 && ! move.horizon()){
                double h = min(0.001, left);
                move.step(h);     // 스텝 갱신
                left -= h;      //남은거리
            }

            if(move.horizon()){    // 지평선 닫았을시 종료
                playing = false;
                StopMusicStream(sound);
            }
        }

        //시간 지연율에 따른 소리변화
        if(started){
            UpdateMusicStream(sound);                             
            SetMusicPitch(sound, (float)max(0.01, move.rate()));          //재생속도 == 시간지연율 따라감, 0.01 = 지연율 하한
        }

        //쉐이더..
        BeginDrawing();
        ClearBackground(BLACK);

        //블랙홀 그리기: 셰이더에 값을 넘기고, 화면 전체를 셰이더로 칠한다
        float res[]  = {(float)GetRenderWidth(), (float)GetRenderHeight()};
        float cam_d   = (float)move.r();                  // 카메라 거리
        float watch_h    = 8.0 * DEG2RAD;                   // 시선 높이 라디안
        float now_t   = (float)GetTime();                 // 프로그램 시간
        
        //시선과 각도
        const float whatch = 1.0;
        float yaw = (float)(-whatch * ::atan2(L / move.r(), max(-move.r_v(), 1e-9)));       //옆으로 가는 속도와 안쪽으로 가는 속도 곱하기
        float pi     = (float)move.pi();               // 블랙홀 둘레를 도는 각도

        //setSahderValue(쉐이더, 자리번호, 값 주소, 값 종류)
        SetShaderValue(bh_shader, loc_res,  res,     SHADER_UNIFORM_VEC2);
        SetShaderValue(bh_shader, loc_r,    &cam_d,  SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_el,   &watch_h,   SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_time, &now_t,  SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_yaw,  &yaw,    SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_phi,  &pi,     SHADER_UNIFORM_FLOAT);
        
        BeginShaderMode(bh_shader);
        DrawRectangle(0, 0, W, H, WHITE);   //백지에 쉐이더 그리기
        EndShaderMode();    //종료

        //화면 출력 글자들
        float y = 22;
        auto right_line = [&](const char* text, float size, Color color, float spacing) {
            Vector2 w = MeasureTextEx(font, text, size, 1);
            DrawTextEx(font, text, Vector2{ W - 24 - w.x, y }, size, 1, color);
            y += size + spacing;
        };
        right_line("time dilation 1Sec", 20, Fade(WHITE, 0.45f), 2);
        right_line(TextFormat("%.2f", move.rate()), 56, Fade(WHITE, 0.9f), 10);
        right_line(TextFormat("%.0f km", move.r() * rs_km), 18, Fade(WHITE, 0.4f), 4);
        
        DrawTextEx(font, "space: start / pause    r: reset", Vector2{30, (float)H - 44}, 20, 1, Fade(WHITE, 0.35f));
        EndDrawing();
    }

    UnloadShader(bh_shader);
    UnloadFont(font);
    UnloadMusicStream(sound);
    CloseAudioDevice();
    CloseWindow();
}