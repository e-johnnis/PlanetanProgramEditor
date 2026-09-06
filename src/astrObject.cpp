#include<ppe.hpp>
#include<opencv2/opencv.hpp>
#include<cmath>

namespace ppe {

    float diffuseSphere(float phase) { // rad
        return ((1.0 - phase / M_PI) * std::cos(phase) + std::sin(phase) / M_PI) * 2.0 / 3.0;
    }

    cv::Vec3f getPlanetEcl(const Planet& planet, double cy) {
        double a = planet.initElem.a        + planet.deltaElem.a    * cy;
        double e = planet.initElem.e        + planet.deltaElem.e    * cy;
        double incl = planet.initElem.incl  + planet.deltaElem.incl * cy;
        double ml = planet.initElem.ml      + planet.deltaElem.ml   * cy;
        double peri = planet.initElem.peri  + planet.deltaElem.peri * cy;
        double node = planet.initElem.node  + planet.deltaElem.node * cy;

        double arg = peri - node;   // argument of perihelion [rad]
        double ft = planet.addElem.f * cy;

        // mean anomaly
        double m = ml - peri + planet.addElem.b * cy * cy + planet.addElem.c * std::cos(ft) + planet.addElem.s * std::sin(ft);

        // eccentric anomaly
        double ee = m;
        for(int i = 1; i <= 10; i++) ee += 2.0 * std::cyl_bessel_j(i, i * e) * std::sin(i * m) / i;

        // get position
        cv::Vec3f pp(a * (std::cos(ee) - e), a * std::sqrt(1.0 - e * e) * std::sin(ee), 0.0);
        return rotationZ(arg) * rotationX(-incl) * rotationZ(node) * pp;
    }

}