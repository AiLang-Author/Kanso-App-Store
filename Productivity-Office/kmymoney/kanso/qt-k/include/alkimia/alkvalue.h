#pragma once
#include <KLocalizedString>
#include <alkimia/alkversion.h>
#include <gmpxx.h>

#include <QChar>
#include <QString>

class AlkValue {
public:
    enum RoundingMethod {
        RoundNever = 0,
        RoundFloor,
        RoundCeil,
        RoundTruncate,
        RoundPromote,
        RoundHalfDown,
        RoundHalfUp,
        RoundRound
    };

    AlkValue();
    AlkValue(int v);
    AlkValue(long v);
    AlkValue(long long v);
    AlkValue(double amount, unsigned int denom);
    AlkValue(const QString& text, const QChar& decimalSeparator = QLatin1Char('.'));
    AlkValue(const mpz_class& num, const mpz_class& den);
    AlkValue(const AlkValue& o);
    AlkValue& operator=(const AlkValue& o);
    AlkValue& operator=(const QString& text);
    virtual ~AlkValue();

    mpq_class& valueRef();
    const mpq_class& valueRef() const;

    AlkValue abs() const;
    AlkValue operator-() const;
    AlkValue operator+(const AlkValue& o) const;
    AlkValue operator-(const AlkValue& o) const;
    AlkValue operator*(const AlkValue& o) const;
    AlkValue operator/(const AlkValue& o) const;
    AlkValue operator*(int factor) const;
    AlkValue& operator+=(const AlkValue& o) { m_val = m_val + o.m_val; return *this; }
    AlkValue& operator-=(const AlkValue& o) { m_val = m_val - o.m_val; return *this; }
    AlkValue& operator*=(const AlkValue& o) { m_val = m_val * o.m_val; return *this; }
    AlkValue& operator/=(const AlkValue& o) { m_val = m_val / o.m_val; return *this; }
    AlkValue& canonicalize() { m_val.canonicalize(); return *this; }

    bool operator==(const AlkValue& o) const;
    bool operator!=(const AlkValue& o) const;
    bool operator<(const AlkValue& o) const;
    bool operator>(const AlkValue& o) const;
    bool operator<=(const AlkValue& o) const;
    bool operator>=(const AlkValue& o) const;

    AlkValue convertDenominator(long long denom, RoundingMethod how = RoundRound) const;
    AlkValue convertDenominator(const mpz_class& denom, RoundingMethod how = RoundRound) const;
    AlkValue convertPrecision(int precision, RoundingMethod how = RoundRound) const {
        mpz_class denom(1);
        if (precision < 0)
            precision = 0;
        for (int i = 0; i < precision; ++i)
            denom = denom * 10L;
        return convertDenominator(denom, how);
    }

    QString toString() const;
    double toDouble() const;

protected:
    mpq_class m_val;
};
