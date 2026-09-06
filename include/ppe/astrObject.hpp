#ifndef __PPE_ASTROBJECT_HPP
#define __PPE_ASTROBJECT_HPP 0

#include<opencv2/opencv.hpp>

#define PPE_STAR_NAME_MAX 16
#define PPE_CONSTLINE_STARS_MAX 64

namespace ppe {

    struct Star {
        int catalogNum;
        cv::Vec3f ecl;
        cv::Vec3f color;    // BGR
        float magnitude;
        int x = -1;
        int y = -1;
        cv::Vec3f levels;
        char name[PPE_STAR_NAME_MAX];
    };

    struct PlanetaryElements {
        double a;       // semi-axis major [au]
        double e;       // eccentricity [rad]
        double incl;    // inclination [rad]
        double ml;      // mean longitude [rad]
        double peri;    // perihelion [rad]
        double node;    // ascending node [rad]
    };

    struct AdditionalElements {
        double b = 0;
        double c = 0;
        double s = 0;
        double f = 0;
    };

    struct Planet {
        PlanetaryElements initElem;
        PlanetaryElements deltaElem;    // [/cy]
        AdditionalElements addElem;
        float absMagnitude;
        cv::Vec3f color;    // BGR
        int x = -1;
        int y = -1;
        cv::Vec3f levels;
        char name[16];
    };

    struct ConstLine {
        char name[4];
        int starIndices[PPE_CONSTLINE_STARS_MAX];
        float level = 0;
    };

    float diffuseSphere(float);

    cv::Vec3f getPlanetEcl(const Planet&, double);

    //      a [au]          e [rad]         incl [rad]          ml [rad]            peri [rad]          node [rad]
    const Planet mercury = {
        {   0.38709927,     0.20563593,     -0.1222599479,      4.402598684,        1.351893576,        0.8435309955    },
        {   0.00000037,     0.00001906,     0.0001038032827,    2608.790305,        0.002800850104,     -0.002187609822 },
        {},
        -0.4,   { 0xFF/255.0, 0xF5/255.0, 0xF9/255.0 }, -1, -1, {},// white
        "Mercury"
    };

    const Planet venus = {
        {   0.72333566,     0.00677672,     -0.05924827411,     3.176134456,        2.296896356,        1.338315722 },
        {   0.0000039,      -0.00004107,    0.00001376890247,   1021.32855,         0.00004683224529,   -0.004846677755 },
        {},
        -4.4,   { 0xE3/255.0, 0xED/255.0, 0xFF/255.0 }, -1, -1, {}, // yellow
        "Venus"
    };

    const Planet emBary = {
        {   1.00000261,     0.01671123,     -0.0000002672099085,    1.753437557,    1.796601474,        0   },
        {   0.00000562,     -0.00004392,    -0.0002259621932,   628.3075779,        0.005642189403,     0   },
        {},
        99,     {}, -1, -1, {},
        "EM Bary"
    };

    const Planet mars = {
        {   1.52371034,     0.0933941,      0.03228320542,      -0.07947238154,     -0.4178951712,      0.8649771297    },
        {   0.00001847,     0.0000788,      -0.000141918132,    334.0613017,        0.007756433088,     -0.005106369657 },
        {},
        -1.5,   { 0x6C/255.0, 0xB5/255.0, 0xFF/255.0 }, -1, -1, {}, // red
        "Mars"
    };

    const Planet jupiter = {
        {   5.202887,       0.04838624,     0.02276602153,      0.6003311379,       0.2570604668,       1.753600526 },
        {   -0.00011607,    -0.00013253,    -0.00003206414182,  52.96631189,        0.003709290314,     0.003572532946  },
        {   -0.000002173283985, 0.00105837813,      -0.006219557235,    0.6693555848    },
        -9.4,   { 0xE3/255.0, 0xED/255.0, 0xFF/255.0 }, -1, -1, {}, // yellow
        "Jupiter"
    };

    const Planet saturn = {
        {   9.53667594,     0.05386179,     0.04338874331,      0.8718660372,       1.61615531,         1.983783543 },
        {   -0.0012506,     -0.00050991,    0.00003379114511,   21.33653879,        -0.007312443666,    -0.005038380531 },
        {   0.00000452022823,   -0.002344757173,    0.01524024068,      0.6693555848    },
        -9.7,   { 0xE3/255.0, 0xED/255.0, 0xFF/255.0 }, -1, -1, {}, // yellow
        "Saturn"
    };

    const Planet uranus = {
        {   19.18916464,    0.04725744,     0.01348507406,      5.467036266,        2.983714992,        1.291839044 },
        {   -0.00196176,    -0.00004397,    -0.00004240085432,  7.478422172,        0.007121865057,     0.0007401224027 },
        {   0.00001018068006,   -0.01705742532,     0.003087355674,     0.133871117 },
        -7.2,   { 0xFF/255.0, 0xE0/255.0, 0xD5/255.0 }, -1, -1, {}, // light blue
        "Uranus"
    };

    const Planet neptune = {
        {   30.06992276,    0.00859048,     0.03089308645,      -0.9620260019,      0.784783149,        2.300068641 },
        {   0.00026291,     0.00005105,     0.00000617357863,   3.812836741,        -0.005627197025,    -0.00008877861586   },
        {   -0.000007216587391, 0.01192868281,      -0.001773699055,    0.133871117 },
        -6.9,   { 0xFF/255.0, 0xB5/255.0, 0x92/255.0 }, -1, -1, {}, // ultra blue
        "Neptune"
    };

}

#endif