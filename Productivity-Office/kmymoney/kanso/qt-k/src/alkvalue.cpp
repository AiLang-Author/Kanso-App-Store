#include <alkimia/alkvalue.h>

#include <QLocale>
#include <QRegularExpression>
#include <QtGlobal>

namespace {
mpq_class parseAmount(const QString& text, QChar decimalSeparator)
{
    QString s = text.trimmed();
    if (s.isEmpty())
        return mpq_class(0);
    if (!decimalSeparator.isNull() && decimalSeparator != QLatin1Char('.'))
        s.replace(decimalSeparator, QLatin1Char('.'));
    s.remove(QLatin1Char(' '));
    s.remove(QChar(0x00A0));

    const int slash = s.indexOf(QLatin1Char('/'));
    if (slash > 0) {
        const mpz_class num(s.left(slash).toLatin1().constData(), 10);
        const mpz_class den(s.mid(slash + 1).toLatin1().constData(), 10);
        return mpq_class(num, den);
    }

    bool neg = false;
    if (s.startsWith(QLatin1Char('-'))) {
        neg = true;
        s.remove(0, 1);
    } else if (s.startsWith(QLatin1Char('+'))) {
        s.remove(0, 1);
    }
    const int dot = s.indexOf(QLatin1Char('.'));
    QString whole = dot < 0 ? s : s.left(dot);
    QString frac = dot < 0 ? QString() : s.mid(dot + 1);
    frac.remove(QRegularExpression(QStringLiteral("[^0-9]")));
    whole.remove(QRegularExpression(QStringLiteral("[^0-9]")));
    if (whole.isEmpty())
        whole = QStringLiteral("0");
    mpz_class num((whole + frac).toLatin1().constData(), 10);
    mpz_class den(1);
    mpz_ui_pow_ui(den.get_mpz_t(), 10, static_cast<unsigned long>(frac.size()));
    mpq_class out(num, den);
    if (neg)
        out = -out;
    return out;
}
}

AlkValue::AlkValue() = default;
AlkValue::AlkValue(int v) : m_val(static_cast<long>(v)) {}
AlkValue::AlkValue(long v) : m_val(v) {}
AlkValue::AlkValue(long long v) : m_val(mpz_class(v)) {}
AlkValue::AlkValue(const AlkValue& o) = default;
AlkValue::~AlkValue() = default;

AlkValue::AlkValue(double amount, unsigned int denom)
{
    if (denom == 0)
        denom = 1;
    const double scaled = amount * static_cast<double>(denom);
    const long long num = static_cast<long long>(scaled >= 0 ? scaled + 0.5 : scaled - 0.5);
    m_val = mpq_class(mpz_class(num), mpz_class(static_cast<unsigned long>(denom)));
}

AlkValue::AlkValue(const QString& text, const QChar& decimalSeparator)
    : m_val(parseAmount(text, decimalSeparator))
{
}

AlkValue::AlkValue(const mpz_class& num, const mpz_class& den)
    : m_val(num, den)
{
}

AlkValue& AlkValue::operator=(const AlkValue& o)
{
    if (this != &o)
        m_val = o.m_val;
    return *this;
}

AlkValue& AlkValue::operator=(const QString& text)
{
    m_val = parseAmount(text, QLatin1Char('.'));
    return *this;
}

mpq_class& AlkValue::valueRef() { return m_val; }
const mpq_class& AlkValue::valueRef() const { return m_val; }

AlkValue AlkValue::abs() const
{
    AlkValue out(*this);
    if (mpq_sgn(out.m_val.get_mpq_t()) < 0)
        out.m_val = -out.m_val;
    return out;
}

AlkValue AlkValue::operator-() const
{
    AlkValue out(*this);
    out.m_val = -out.m_val;
    return out;
}

AlkValue AlkValue::operator+(const AlkValue& o) const { AlkValue r; r.m_val = m_val + o.m_val; return r; }
AlkValue AlkValue::operator-(const AlkValue& o) const { AlkValue r; r.m_val = m_val - o.m_val; return r; }
AlkValue AlkValue::operator*(const AlkValue& o) const { AlkValue r; r.m_val = m_val * o.m_val; return r; }
AlkValue AlkValue::operator/(const AlkValue& o) const { AlkValue r; r.m_val = m_val / o.m_val; return r; }
AlkValue AlkValue::operator*(int factor) const { AlkValue r; r.m_val = m_val * static_cast<long>(factor); return r; }

bool AlkValue::operator==(const AlkValue& o) const { return m_val == o.m_val; }
bool AlkValue::operator!=(const AlkValue& o) const { return m_val != o.m_val; }
bool AlkValue::operator<(const AlkValue& o) const { return m_val < o.m_val; }
bool AlkValue::operator>(const AlkValue& o) const { return m_val > o.m_val; }
bool AlkValue::operator<=(const AlkValue& o) const { return m_val <= o.m_val; }
bool AlkValue::operator>=(const AlkValue& o) const { return m_val >= o.m_val; }

QString AlkValue::toString() const
{
    const mpz_class n = m_val.get_num();
    const mpz_class d = m_val.get_den();
    if (d == 1)
        return QString::fromStdString(n.get_str());
    return QString::fromStdString(n.get_str()) + QLatin1Char('/') + QString::fromStdString(d.get_str());
}

double AlkValue::toDouble() const { return m_val.get_d(); }

AlkValue AlkValue::convertDenominator(long long denom, RoundingMethod how) const
{
    return convertDenominator(mpz_class(denom), how);
}

AlkValue AlkValue::convertDenominator(const mpz_class& denomIn, RoundingMethod how) const
{
    mpz_class denom = denomIn;
    mpz_class inNum(mpq_numref(m_val.get_mpq_t()));
    const int sign = sgn(inNum);
    if (sign == 0 || mpz_sgn(denom.get_mpz_t()) == 0)
        return AlkValue(0);

    if (mpz_cmpabs(denom.get_mpz_t(), mpq_denref(m_val.get_mpq_t())) == 0)
        return *this;

    mpz_class inDen(mpq_denref(m_val.get_mpq_t()));
    if (sgn(inDen) < 0) {
        inNum = inNum * (-inDen);
        inDen = mpz_class(1);
    }

    mpz_class outNum;
    mpz_class remainder;
    int denomNeg = 0;
    mpz_class cmpDen;

    if (sgn(denom) < 0) {
        denom = -denom;
        denomNeg = 1;
        const mpz_class tempA = ::abs(inNum);
        const mpz_class tempBc = inDen * denom;
        remainder = tempA % tempBc;
        outNum = tempA / tempBc;
        cmpDen = tempBc;
    } else {
        const mpq_class temp(denom, inDen);
        outNum = ::abs(inNum * temp.get_num());
        remainder = outNum % temp.get_den();
        outNum = outNum / temp.get_den();
        cmpDen = temp.get_den();
    }

    if (remainder != 0) {
        const mpz_class twice = remainder * 2;
        auto bump = [&]() { outNum = outNum + 1; };
        switch (how) {
        case RoundFloor:
            if (sign < 0) bump();
            break;
        case RoundCeil:
            if (sign > 0) bump();
            break;
        case RoundTruncate:
        case RoundNever:
            break;
        case RoundPromote:
            bump();
            break;
        case RoundHalfDown:
            if (twice > cmpDen) bump();
            break;
        case RoundHalfUp:
            if (twice >= cmpDen) bump();
            break;
        case RoundRound:
            if (twice > cmpDen)
                bump();
            else if (twice == cmpDen && (outNum % 2) != 0)
                bump();
            break;
        }
    }
    Q_UNUSED(denomNeg);
    return AlkValue(outNum * sign, denom);
}
