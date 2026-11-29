#include <cmath>
#include <stdexcept>
#include "data.hpp"
using namespace std;

class schwarzschild_blackhole{
public:
    schwarzschild_blackhole(double sol_count) {set_mass(sol_count);} //질량생성


    //코시슈바르츠 반지름 2(G*kg)/(c^2)
    double schwarzschild_radius(double mass_kg){
    return 2*(fixed::G * mass_kg) / pow(fixed::c, 2);   //이거는 사건의 지평선 반지름
    }

    void set_mass(double sol_count){
    Rs = schwarzschild_radius(sol_count * fixed::M_SUN); //태양질량 개수 -> kg -> 사건의 지평선 반지름
    }

    double event_horizon() const{return Rs;}

private:
    double Rs = 0.0;
};

class falling{
public:
    explicit falling(double now_r, double L = 0.0) : r_(now_r), L_(L) {
        if (now_r <= 1.0) throw std::domain_error("error");
        // 시작점에서 반지름 방향 속도가 0이라고 놓고 에너지 계산
        E_ = std::sqrt((1.0 - 1.0 / now_r) * (1.0 + L * L / (now_r * now_r)));
    }

    double r() const {return r_;}
    double phi() const {return phi_;}        // 돈 각도 (라디안)
    double v() const {return v_;}            // 반지름 방향 속도 (안쪽이 음수)
    double tau() const {return tau_;}
    double rate() const {return (1.0 - (1.0 / r_)) / E_;}
    bool at_horizon() const {return r_ <= 1.001;}

    //한걸음 뒤엔~ 내가 있었는데~
    void step(double d_tau_){   //사용자 시간
        phi_ += L_ / (r_ * r_) * d_tau_;    //도는 각도

        // 안쪽으로 당기는 중력 + 돌면서 생기는 바깥쪽 힘 + 상대론 보정
        double a = -0.5 / std::pow(r_, 2)
                 + (L_ * L_) / std::pow(r_, 3)
                 - 1.5 * (L_ * L_) / std::pow(r_, 4);
        v_   += a * d_tau_; //속도 갱신
        r_   += v_ * d_tau_;    //위치갱신
        //고유시간
        tau_ += d_tau_;
    }

private:
    double r_, L_, E_ = 0, v_ = 0, phi_ = 0, tau_ = 0;
};
