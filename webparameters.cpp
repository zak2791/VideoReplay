#include "webparameters.h"
#include "qregularexpression.h"

WebParameters::WebParameters(QString r, int f):resolution(normalizeResolution(r)), fps(f) {}

    const QString& WebParameters::getResolution() const { return resolution; }
    int WebParameters::getFps() const { return fps; }

    // Равенство и неравенство
    bool WebParameters::operator==(const WebParameters& other) const {
        return resolution == other.resolution && fps == other.fps;
    }
    bool WebParameters::operator!=(const WebParameters& other) const {
        return !(*this == other);
    }

    // Сравнение по FPS
    bool WebParameters::operator<(const WebParameters& other) const {
        return fps < other.fps;
    }
    bool WebParameters::operator>(const WebParameters& other) const {
        return fps > other.fps;
    }
    bool WebParameters::operator<=(const WebParameters& other) const {
        return fps <= other.fps;
    }
    bool WebParameters::operator>=(const WebParameters& other) const {
        return fps >= other.fps;
    }


    QString WebParameters::normalizeResolution(QString r) {
        static QRegularExpression exp = QRegularExpression("\\s+");
        r.replace(QChar('x'), 'x');
        r.remove(exp);
        return r;
    }
