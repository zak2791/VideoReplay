#ifndef WEBPARAMETERS_H
#define WEBPARAMETERS_H

#include <QString>

class WebParameters
{
public:
    explicit WebParameters(QString, int);

    const QString& getResolution() const;
    int getFps() const;

    bool operator==(const WebParameters& other) const;
    bool operator!=(const WebParameters& other) const;

    bool operator<(const WebParameters& other) const;
    bool operator>(const WebParameters& other) const;
    bool operator<=(const WebParameters& other) const;
    bool operator>=(const WebParameters& other) const;


private:
    static QString normalizeResolution(QString);

    QString resolution;
    int fps;

};

#endif // WEBPARAMETERS_H
