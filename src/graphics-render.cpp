#include<ppe.hpp>

namespace ppe {

    // img: BGR float
    void Graphics::_renderLayers(cv::Mat& img) {
        float ph = 0.5 * std::min(_config.height, _config.width) / std::tan(0.25 * _status.fov);
        float hw = 0.5 * (_config.width-1), hh = 0.5 * (_config.height-1);

        cv::Mat az, eq, ecl;
        cv::Matx33f rot = __calcLoc(az, eq, ecl);
        __calcStars(rot, ph, hw, hh);
        cv::Vec3f emb = __calcPlanets(rot, ph, hw, hh);

        cv::Mat mcpy = img.clone();
        img.release();
        __renderStars(mcpy);
        __renderPlanets(mcpy);
        cv::filter2D(mcpy, img, -1, _diffractionKernel);
        mcpy.release();

        __renderConstLines(img);
        __renderGrids(img, az, eq, ecl);
        __renderFigures(img);

        __renderSun(img, rot, emb, ph, hw, hh);
        __renderMoon(img, rot, ph, hw, hh);
        __renderLabels(img);
        __renderSky(img, az);

        az.release();
        eq.release();
        ecl.release();
    }


    // base: BGR float
    // top: BGRA float
    void Graphics::__overlay(cv::Mat& base, const cv::Mat& top) const {
        cv::Vec3f* pbase = reinterpret_cast<cv::Vec3f*>(base.data);
        const cv::Vec4f* ptop = reinterpret_cast<const cv::Vec4f*>(top.data);

        #pragma omp parallel for
        for(int i = 0; i < _imagePixels; i++) {
            for(int j = 0; j < 3; j++) pbase[i][j] = pbase[i][j] * (1.0 - ptop[i][3]) + ptop[i][j] * ptop[i][3];
        }
    }

    // base: BGR float
    // top: BGR float
    void Graphics::__overlay(cv::Mat& base, const cv::Mat& top, float alpha) const {
        cv::Vec3f* pbase = reinterpret_cast<cv::Vec3f*>(base.data);
        const cv::Vec3f* ptop = reinterpret_cast<const cv::Vec3f*>(top.data);

        #pragma omp parallel for
        for(int i = 0; i < _imagePixels; i++) {
            if(ptop[i][0] > 0 || ptop[i][1] > 0 || ptop[i][2] > 0) {
                for(int j = 0; j < 3; j++) pbase[i][j] = pbase[i][j] * (1.0 - alpha) + ptop[i][j] * alpha;
            }
        }
    }

    // az: az, el
    // eq: ra, dec
    // ecl: bet, lam
    // return: rotation matrix (ecl->xy)
    cv::Matx33f Graphics::__calcLoc(cv::Mat& az, cv::Mat& eq, cv::Mat& ecl) const {
        az.create(_config.height, _config.width, CV_32FC2);
        eq.create(_config.height, _config.width, CV_32FC2);
        ecl.create(_config.height, _config.width, CV_32FC2);

        float ph = std::tan(0.25 * _status.fov);
        float hw = 0.5 * (_config.width-1), hh = 0.5 * (_config.height-1);
        float pov = std::min(hw, hh);

        cv::Vec2f* paz = reinterpret_cast<cv::Vec2f*>(az.data);
        cv::Vec2f* peq = reinterpret_cast<cv::Vec2f*>(eq.data);
        cv::Vec2f* pecl = reinterpret_cast<cv::Vec2f*>(ecl.data);

        cv::Matx33f xy2az = rotationZ(-_status.azimuth) * rotationX(_status.elevation - 0.5 * M_PI);
        cv::Matx33f az2eq = rotationZ(_status.longitude + _status.simTime * ROT_SIDEREAL + M_PI + 0.196887127021) * rotationX(_status.latitude - 0.5 * M_PI);
        cv::Matx33f eq2ecl = rotationZ(-ROT_PRECESSION * _status.simTime) * rotationX(-TILT_EARTH);
        cv::Matx33f xy2ecl = eq2ecl * az2eq * xy2az;

        #pragma omp parallel for
        for(int i = 0; i < _imagePixels; i++) {
            int x = i % _config.width, y = i / _config.width;
            float fx = (x - hw) / pov, fy = (y - hh) / pov;

            float phi = std::atan2(fy, fx);
            float theta = 2.0 * std::atan(std::sqrt(fx*fx+fy*fy) * ph);
            cv::Vec3f vxy(
                std::cos(phi) * std::sin(theta),
                std::sin(phi) * std::sin(theta),
                std::cos(theta)
            );

            cv::Vec3f vaz = xy2az * vxy;
            paz[i][0] = -std::atan2(vaz[0], vaz[1]);
            paz[i][1] = std::asin(vaz[2]);

            cv::Vec3f veq = az2eq * vaz;
            peq[i][0] = -std::atan2(veq[0], veq[1]);
            peq[i][1] = std::asin(veq[2]);

            cv::Vec3f vecl = eq2ecl * veq;
            pecl[i][0] = -std::atan2(vecl[0], vecl[1]);
            pecl[i][1] = std::asin(vecl[2]);
        }

        return xy2ecl.inv();
    }

    void Graphics::__calcStars(const cv::Matx33f& ecl2xy, float ph, float hw, float hh) {
        #pragma omp parallel for
        for(int i = 0; i < _stars.size(); i++) {
            cv::Vec3f vxy = ecl2xy * _stars[i].ecl;
            float phi = std::atan2(vxy[1], vxy[0]), theta = std::acos(vxy[2]);
            float tt = std::tan(theta * 0.5);

            _stars[i].x = (int)(ph * std::cos(phi) * tt + hw);
            _stars[i].y = (int)(ph * std::sin(phi) * tt + hh);
            for(int j = 0; j < 3; j++) _stars[i].levels[j] = _stars[i].color[j] * std::pow(10.0f, (4.0f - _stars[i].magnitude) / 3.0f) * _status.lvStars;
        }
    }

    cv::Vec3f Graphics::__calcPlanets(const cv::Matx33f& ecl2xy, float ph, float hw, float hh) {
        double cy = _status.simTime / 36525.0;
        cv::Vec3f ve = getPlanetEcl(emBary, cy);

        #pragma omp parallel for
        for(int i = 0; i < _planets.size(); i++) {
            cv::Vec3f vp = getPlanetEcl(_planets[i], cy);
            cv::Vec3f vd = vp - ve;
            cv::Vec3f vxy = ecl2xy * vd;
            float dp = std::sqrt(vp.dot(vp));
            float dd = std::sqrt(vd.dot(vd));
            float dxy = std::sqrt(vxy.dot(vxy));
            float phase = std::acos(vp.dot(vd) / (dp * dd));
            float magnitude = _planets[i].absMagnitude + 5.0 * std::log10(dp * dd) - 2.5 * std::log10(diffuseSphere(phase));

            float phi = std::atan2(vxy[1], vxy[0]), theta = std::acos(vxy[2] / dd);
            float tt = std::tan(theta * 0.5);

            _planets[i].x = (int)(ph * std::cos(phi) * tt + hw);
            _planets[i].y = (int)(ph * std::sin(phi) * tt + hh);
            for(int j = 0; j < 3; j++) _planets[i].levels[j] = _planets[i].color[j] * std::pow(10.0f, (4.0f - magnitude) / 3.0f) * _status.lvPlanets;
        }

        return ve;
    }

    ConstLine* Graphics::__findConst(const char* name){
        for(int i = 0; i < _constLines.size(); i++) {
            if(!std::strcmp(_constLines[i].name, name)) return &_constLines[i];
        }
        return nullptr;
    }

    int Graphics::__findStarIdx(const char* name) {
        int catalogNum = std::atoi(name);
        for(int i = 0; i < _stars.size(); i++) {
            if(catalogNum && catalogNum == _stars[i].catalogNum) return i;
            else if(std::strlen(name) && !std::strcmp(name, _stars[i].name)) return i;
        }
        return -1;
    }

    // img: BGR float
    void Graphics::__renderStars(cv::Mat& img) const {
        if(_status.lvStars <= 0) return;

        cv::Vec3f* pimg = reinterpret_cast<cv::Vec3f*>(img.data);

        for(int i = 0; i < _stars.size(); i++) {
            int x = _stars[i].x, y = _stars[i].y;
            if((x >= 0) && (x < _config.width) && (y >= 0) && (y < _config.height)) {
                int ipx = x + y * _config.width;
                for(int j = 0; j < 3; j++) pimg[ipx][j] += _stars[i].levels[j];
            }
        }
    }

    // img: BGR float
    void Graphics::__renderPlanets(cv::Mat& img) const {
        if(_status.lvPlanets <= 0) return;

        cv::Vec3f* pimg = reinterpret_cast<cv::Vec3f*>(img.data);

        for(int i = 0; i < _planets.size(); i++) {
            int x = _planets[i].x, y = _planets[i].y;
            if((x >= 0) && (x < _config.width) && (y >= 0) && (y < _config.height)) {
                int ipx = x + y * _config.width;
                for(int j = 0; j < 3; j++) pimg[ipx][j] += _planets[i].levels[j];
            }
        }
    }

    // img BGR float
    void Graphics::__renderLabels(cv::Mat& img) const {

        float lv = _status.lvPlanetLabels * _status.lvPlanets;
        if(lv > 0.0) {
            cv::Mat layer = cv::Mat::zeros(img.size(), CV_32FC3);
            for(int i = 0; i < _planets.size(); i++) {
                cv::putText(
                    layer, _planets[i].name,
                    cv::Point(_planets[i].x + PPE_LABEL_OFFSET, _planets[i].y - PPE_LABEL_OFFSET), cv::FONT_HERSHEY_DUPLEX, PPE_LABEL_SIZE,
                    cv::Scalar(_planets[i].color[0], _planets[i].color[1], _planets[i].color[2])
                );
            }
            __overlay(img, layer, lv);
            layer.release();
        }

        if(_status.lvTimeLabel > 0.0) {
            cv::Mat layer = cv::Mat::zeros(img.size(), CV_32FC3);
            char dtstr[32];
            dateTimeToString(_status.simTime, _status.timezone, dtstr);

            cv::putText(
                layer, dtstr,
                cv::Point(PPE_LABEL_OFFSET, 3 * PPE_LABEL_OFFSET), cv::FONT_HERSHEY_DUPLEX, PPE_LABEL_SIZE,
                cv::Scalar(1, 1, 1)
            );
            __overlay(img, layer, _status.lvTimeLabel);
            layer.release();
        }
    }

    // img: BGR float
    void Graphics::__renderSun(cv::Mat& img, const cv::Matx33f& ecl2xy, const cv::Vec3f& emBary, float ph, float hw, float hh) const {
        if(_status.lvSun <= 0) return;

        int rs = (int)(std::tan(0.00436332313) * ph);
        cv::Vec3f vxy = ecl2xy * (-emBary);
        float dist = std::sqrt(vxy.dot(vxy));

        float phi = std::atan2(vxy[1], vxy[0]), theta = std::acos(vxy[2] / dist);
        float tt = std::tan(theta * 0.5);

        cv::Point ctr((int)(ph * std::cos(phi) * tt + hw), (int)(ph * std::sin(phi) * tt + hh));

        cv::circle(img, ctr, rs, cv::Scalar(0.5, 0.5, 1.0, _status.lvSun), -1);

        if(_status.lvPlanetLabels > 0) {
            cv::Mat layer = cv::Mat::zeros(img.size(), CV_32FC3);
            cv::putText(layer, "Sun", ctr + cv::Point(PPE_LABEL_OFFSET, -PPE_LABEL_OFFSET), cv::FONT_HERSHEY_DUPLEX, PPE_LABEL_SIZE, cv::Scalar(0.5, 0.5, 1.0));
            __overlay(img, layer, _status.lvSun * _status.lvPlanetLabels);
            layer.release();
        }
    }

    // img: BGR float
    void Graphics::__renderMoon(cv::Mat& img, const cv::Matx33f& ecl2xy, float ph, float hw, float hh) const {
        if(_status.lvMoon <= 0) return;

        int rs = (int)(std::tan(0.00436332313) * ph);

        double t = _status.simTime / 36525.0;
        // mean longitude
        double ml = radians(218.3164477 + t * (481267.88123421 + t * (-0.0015786 + t * ( 1.0 / 538841.0 - t / 65194000.0))));
        // mean elongation
        double d = radians(297.8501921 + t * (445267.1114034 + t * (-0.0018819 + t * (1.0 / 545868.0 - t / 113065000.0))));
        // mean anomaly
        double m = radians(134.9633964 + t * (477198.8675055 + t * (0.0087414 + t * (1.0 / 69699.0 - t / 14712000.0))));
        // argument of latitude
        double f = radians(93.2720950 + t * (483202.0175233 + t * (-0.0036539 + t * (-1.0/3526000.0 + t / 863310000.0))));

        // ecliptic longitude(lam) and latitude(bet)
        double lam = ml + radians(6.289 * std::sin(m) + 1.274 * std::sin(2*d - m) + 0.0658 * std::sin(2*d) + 0.214 * std::sin(2*m) - 0.186 * std::sin(m) - 0.114 * std::sin(2*f));
        double bet = radians(5.128 * std::sin(f) + 0.280 * std::sin(m + f) + 0.277 * std::sin(m - f) + 0.173 * std::sin(2*d -f));

        cv::Vec3f vm = { (float)(std::cos(lam) * std::cos(bet)), (float)(std::sin(lam) * std::cos(bet)), (float)std::sin(bet) };
        cv::Vec3f vxy = ecl2xy * vm;
        float dist = std::sqrt(vxy.dot(vxy));

        float phi = std::atan2(vxy[1], vxy[0]), theta = std::acos(vxy[2] / dist);
        float tt = std::tan(theta * 0.5);

        cv::Scalar cm(0xFF/255.0, 0xF5/255.0, 0xF9/255.0, _status.lvMoon);
        cv::Point ctr((int)(ph * std::cos(phi) * tt + hw), (int)(ph * std::sin(phi) * tt + hh));

        cv::circle(img, ctr, rs, cm, -1);

        if(_status.lvPlanetLabels > 0) {
            cv::Mat layer = cv::Mat::zeros(img.size(), CV_32FC3);
            cv::putText(layer, "Moon", ctr + cv::Point(PPE_LABEL_OFFSET, -PPE_LABEL_OFFSET), cv::FONT_HERSHEY_DUPLEX, PPE_LABEL_SIZE, cm);
            __overlay(img, layer, _status.lvMoon * _status.lvPlanetLabels);
            layer.release();
        }
    }

    // img: BGR float
    void Graphics::__renderConstLines(cv::Mat& img) const {
        cv::Mat layer = cv::Mat::zeros(img.size(), CV_32FC4);
        
        for(int i = 0; i < _constLines.size(); i++) {
            float lv = _constLines[i].level;
            if(lv <= 0) continue;
            cv::Scalar clcol(1.0, 0.8, 0.4, lv);

            for(int j = 0; j < PPE_CONSTLINE_STARS_MAX-1; j++) {
                int sa = _constLines[i].starIndices[j], sb = _constLines[i].starIndices[j+1];
                if((sa < 0) || (sb < 0)) continue;
                int ax = _stars[sa].x, ay = _stars[sa].y, bx = _stars[sb].x, by = _stars[sb].y;

                if(
                    ((ax >= 0) && (ax < _config.width) && (ay >= 0) && (ay < _config.height)) ||
                    ((bx >= 0) && (bx < _config.width) && (by >= 0) && (by < _config.height))
                ) {
                    cv::line(layer, cv::Point(ax, ay), cv::Point(bx, by), clcol, 1);
                }
            }
        }

        __overlay(img, layer);
        layer.release();
    }

    // img: BGR float
    // az: az, el
    // eq: ra, dec
    // ecl: beta, lam
    void Graphics::__renderGrids(cv::Mat& img, const cv::Mat& az, const cv::Mat& eq, const cv::Mat& ecl) const {
        cv::Vec3f* pimg = reinterpret_cast<cv::Vec3f*>(img.data);
        cv::Vec2f* paz = reinterpret_cast<cv::Vec2f*>(az.data);
        cv::Vec2f* peq = reinterpret_cast<cv::Vec2f*>(eq.data);
        cv::Vec2f* pecl = reinterpret_cast<cv::Vec2f*>(ecl.data);

        cv::Vec3f caz(0, _status.lvAzGrid, 0);
        cv::Vec3f ceq(0, 0, _status.lvEqGrid);
        cv::Vec3f cecl(0, 0.8 * _status.lvEcliptic, _status.lvEcliptic);

        #pragma omp parallel for
        for(int i = 0; i < _imagePixels; i++) {
            int iaz = (int)(0.5 + 10.0 * degrees(paz[i][0])) % 150;
            int iel = (int)(0.5 + 10.0 * degrees(paz[i][1])) % 150;
            int ira = (int)(0.5 + 10.0 * degrees(peq[i][0])) % 150;
            int idec = (int)(0.5 + 10.0 * degrees(peq[i][1])) % 150;
            int ilam = (int)(0.5 + 10.0 * degrees(pecl[i][1]));

            for(int j = 0; j < 3; j++) {
                if(!iaz || !iel) {
                    pimg[i][j] *= (1.0f - _status.lvAzGrid);
                    pimg[i][j] += caz[j];
                }
                if(!ira || !idec) {
                    pimg[i][j] *= (1.0f - _status.lvEqGrid);
                    pimg[i][j] += ceq[j];
                }
                if(!ilam) {
                    pimg[i][j] *= (1.0f - _status.lvEcliptic);
                    pimg[i][j] += cecl[j];
                }
            }
        }
    }

    // img: BGR float
    void Graphics::__renderFigures(cv::Mat& img) const {
        cv::Mat layer = cv::Mat::zeros(img.size(), CV_32FC4);

        for(int i = 0; i < _figures.size(); i++) _figures[i]->draw(layer);

        __overlay(img, layer);
        layer.release();
    }

    // img: BGR float
    // az : az, el
    void Graphics::__renderSky(cv::Mat& img, const cv::Mat& az) const {
        if(_status.lvGround <= 0) return;

        cv::Vec3f* pimg = reinterpret_cast<cv::Vec3f*>(img.data);
        const cv::Vec2f* paz = reinterpret_cast<const cv::Vec2f*>(az.data);

        float lug = 1.0 - _status.lvGround;

        #pragma omp parallel for
        for(int i = 0; i < _imagePixels; i++) {
            float sel = std::sin(paz[i][0]);
            float elv = 0.5f * std::pow(1.0f - 2.0f * paz[i][1] / M_PI, 8);
            float lgrow = (1.0f + sel) * elv;
            float ltwil = (1.0f - sel) * elv;

            for(int j = 0; j < 3; j++) {
                float bc = lgrow * _status.lvGrow[j] + ltwil * _status.lvTwilight[j] + _status.lvSky[j];
                pimg[i][j] *= 1.0f - bc;
                pimg[i][j] += bc;

                if(paz[i][1] <= 0) pimg[i][j] *= lug;
            }
        }
    }

}