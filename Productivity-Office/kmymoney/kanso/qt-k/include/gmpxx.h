#pragma once
/* Minimal mpq/mpz subset used by KMyMoney. Implemented on libgmp. */
#include <gmp.h>

#include <string>
#include <utility>

class mpq_class;

class mpz_class {
public:
    mpz_class() { mpz_init(m_); }
    mpz_class(long v) { mpz_init_set_si(m_, v); }
    mpz_class(unsigned long v) { mpz_init_set_ui(m_, v); }
    mpz_class(int v) : mpz_class(static_cast<long>(v)) {}
    mpz_class(unsigned int v) : mpz_class(static_cast<unsigned long>(v)) {}
    mpz_class(long long v) {
        mpz_init(m_);
        const bool neg = v < 0;
        unsigned long long u = neg ? static_cast<unsigned long long>(-(v + 1)) + 1ull : static_cast<unsigned long long>(v);
        mpz_set_ui(m_, static_cast<unsigned long>(u >> 32));
        mpz_mul_2exp(m_, m_, 32);
        mpz_add_ui(m_, m_, static_cast<unsigned long>(u & 0xffffffffull));
        if (neg)
            mpz_neg(m_, m_);
    }
    mpz_class(const char* s, int base = 10) {
        mpz_init(m_);
        if (!s || mpz_set_str(m_, s, base) != 0)
            mpz_set_ui(m_, 0);
    }
    mpz_class(mpz_srcptr src) { mpz_init_set(m_, src); }
    mpz_class(const mpz_class& o) { mpz_init_set(m_, o.m_); }
    mpz_class(mpz_class&& o) noexcept {
        mpz_init(m_);
        mpz_swap(m_, o.m_);
    }
    ~mpz_class() { mpz_clear(m_); }

    mpz_class& operator=(const mpz_class& o) {
        if (this != &o) mpz_set(m_, o.m_);
        return *this;
    }
    mpz_class& operator=(mpz_class&& o) noexcept {
        if (this != &o) mpz_swap(m_, o.m_);
        return *this;
    }
    mpz_class& operator=(long v) { mpz_set_si(m_, v); return *this; }
    mpz_class& operator=(unsigned long v) { mpz_set_ui(m_, v); return *this; }
    mpz_class& operator=(int v) { return *this = static_cast<long>(v); }
    explicit mpz_class(const mpq_class& q);

    mpz_ptr get_mpz_t() { return m_; }
    mpz_srcptr get_mpz_t() const { return m_; }
    std::string get_str(int base = 10) const {
        std::string out(mpz_sizeinbase(m_, base) + 2, '\0');
        mpz_get_str(out.data(), base, m_);
        out.resize(std::char_traits<char>::length(out.data()));
        return out;
    }

    friend class mpq_class;

private:
    mpz_t m_;
};

class mpq_class {
public:
    mpq_class() { mpq_init(m_); }
    mpq_class(long n) { mpq_init(m_); mpq_set_si(m_, n, 1); }
    mpq_class(int n) : mpq_class(static_cast<long>(n)) {}
    mpq_class(double d) { mpq_init(m_); mpq_set_d(m_, d); }
    explicit mpq_class(const mpz_class& n) {
        mpq_init(m_);
        mpz_set(mpq_numref(m_), n.get_mpz_t());
        mpz_set_ui(mpq_denref(m_), 1);
    }
    mpq_class(const mpz_class& n, const mpz_class& d) {
        mpq_init(m_);
        mpz_set(mpq_numref(m_), n.get_mpz_t());
        mpz_set(mpq_denref(m_), d.get_mpz_t());
        if (mpz_sgn(mpq_denref(m_)) == 0)
            mpz_set_ui(mpq_denref(m_), 1);
        mpq_canonicalize(m_);
    }
    mpq_class(const mpq_class& o) { mpq_init(m_); mpq_set(m_, o.m_); }
    mpq_class(mpq_class&& o) noexcept {
        mpq_init(m_);
        mpq_swap(m_, o.m_);
    }
    ~mpq_class() { mpq_clear(m_); }

    mpq_class& operator=(const mpq_class& o) {
        if (this != &o) mpq_set(m_, o.m_);
        return *this;
    }
    mpq_class& operator=(mpq_class&& o) noexcept {
        if (this != &o) mpq_swap(m_, o.m_);
        return *this;
    }

    mpq_ptr get_mpq_t() { return m_; }
    mpq_srcptr get_mpq_t() const { return m_; }
    mpz_class get_num() const { return mpz_class(mpq_numref(m_)); }
    mpz_class get_den() const { return mpz_class(mpq_denref(m_)); }
    double get_d() const { return mpq_get_d(m_); }
    void canonicalize() { mpq_canonicalize(m_); }

private:
    mpq_t m_;
};

inline mpz_class::mpz_class(const mpq_class& q) {
    mpz_init(m_);
    mpz_set_q(m_, q.get_mpq_t());
}

inline int sgn(const mpz_class& z) { return mpz_sgn(z.get_mpz_t()); }
inline int sgn(long v) { return (v > 0) - (v < 0); }
inline mpz_class abs(const mpz_class& z) {
    mpz_class r;
    mpz_abs(r.get_mpz_t(), z.get_mpz_t());
    return r;
}

inline mpz_class operator+(const mpz_class& a, const mpz_class& b) {
    mpz_class r; mpz_add(r.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t()); return r;
}
inline mpz_class operator-(const mpz_class& a, const mpz_class& b) {
    mpz_class r; mpz_sub(r.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t()); return r;
}
inline mpz_class operator*(const mpz_class& a, const mpz_class& b) {
    mpz_class r; mpz_mul(r.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t()); return r;
}
inline mpz_class operator/(const mpz_class& a, const mpz_class& b) {
    mpz_class r;
    if (mpz_sgn(b.get_mpz_t()) != 0) mpz_tdiv_q(r.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t());
    return r;
}
inline mpz_class operator%(const mpz_class& a, const mpz_class& b) {
    mpz_class r;
    if (mpz_sgn(b.get_mpz_t()) != 0) mpz_tdiv_r(r.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t());
    return r;
}
inline mpz_class operator-(const mpz_class& a) {
    mpz_class r; mpz_neg(r.get_mpz_t(), a.get_mpz_t()); return r;
}
inline mpz_class operator+(const mpz_class& a, long b) { return a + mpz_class(b); }
inline mpz_class operator+(long a, const mpz_class& b) { return mpz_class(a) + b; }
inline mpz_class operator-(const mpz_class& a, long b) { return a - mpz_class(b); }
inline mpz_class operator*(const mpz_class& a, long b) { return a * mpz_class(b); }
inline mpz_class operator*(long a, const mpz_class& b) { return mpz_class(a) * b; }
inline mpz_class operator/(const mpz_class& a, long b) { return a / mpz_class(b); }
inline mpz_class operator%(const mpz_class& a, long b) { return a % mpz_class(b); }
inline mpz_class operator%(const mpz_class& a, int b) { return a % static_cast<long>(b); }

inline bool operator==(const mpz_class& a, const mpz_class& b) { return mpz_cmp(a.get_mpz_t(), b.get_mpz_t()) == 0; }
inline bool operator!=(const mpz_class& a, const mpz_class& b) { return !(a == b); }
inline bool operator<(const mpz_class& a, const mpz_class& b) { return mpz_cmp(a.get_mpz_t(), b.get_mpz_t()) < 0; }
inline bool operator>(const mpz_class& a, const mpz_class& b) { return b < a; }
inline bool operator<=(const mpz_class& a, const mpz_class& b) { return !(b < a); }
inline bool operator>=(const mpz_class& a, const mpz_class& b) { return !(a < b); }
inline bool operator==(const mpz_class& a, long b) { return a == mpz_class(b); }
inline bool operator!=(const mpz_class& a, long b) { return a != mpz_class(b); }
inline bool operator<(const mpz_class& a, long b) { return a < mpz_class(b); }
inline bool operator>(const mpz_class& a, long b) { return a > mpz_class(b); }
inline bool operator<=(const mpz_class& a, long b) { return a <= mpz_class(b); }
inline bool operator>=(const mpz_class& a, long b) { return a >= mpz_class(b); }
inline bool operator==(const mpz_class& a, int b) { return a == static_cast<long>(b); }
inline bool operator!=(const mpz_class& a, int b) { return a != static_cast<long>(b); }
inline bool operator>(const mpz_class& a, int b) { return a > static_cast<long>(b); }
inline bool operator<(const mpz_class& a, int b) { return a < static_cast<long>(b); }

inline mpq_class operator+(const mpq_class& a, const mpq_class& b) {
    mpq_class r; mpq_add(r.get_mpq_t(), a.get_mpq_t(), b.get_mpq_t()); return r;
}
inline mpq_class operator-(const mpq_class& a, const mpq_class& b) {
    mpq_class r; mpq_sub(r.get_mpq_t(), a.get_mpq_t(), b.get_mpq_t()); return r;
}
inline mpq_class operator*(const mpq_class& a, const mpq_class& b) {
    mpq_class r; mpq_mul(r.get_mpq_t(), a.get_mpq_t(), b.get_mpq_t()); return r;
}
inline mpq_class operator/(const mpq_class& a, const mpq_class& b) {
    mpq_class r;
    if (mpq_sgn(b.get_mpq_t()) != 0) mpq_div(r.get_mpq_t(), a.get_mpq_t(), b.get_mpq_t());
    return r;
}
inline mpq_class operator-(const mpq_class& a) {
    mpq_class r; mpq_neg(r.get_mpq_t(), a.get_mpq_t()); return r;
}
inline mpq_class operator*(const mpq_class& a, const mpz_class& b) { return a * mpq_class(b); }
inline mpq_class operator*(const mpz_class& a, const mpq_class& b) { return mpq_class(a) * b; }
inline mpq_class operator*(const mpq_class& a, long b) { return a * mpq_class(b); }
inline bool operator==(const mpq_class& a, const mpq_class& b) { return mpq_equal(a.get_mpq_t(), b.get_mpq_t()) != 0; }
inline bool operator!=(const mpq_class& a, const mpq_class& b) { return !(a == b); }
inline bool operator<(const mpq_class& a, const mpq_class& b) { return mpq_cmp(a.get_mpq_t(), b.get_mpq_t()) < 0; }
inline bool operator>(const mpq_class& a, const mpq_class& b) { return b < a; }
inline bool operator<=(const mpq_class& a, const mpq_class& b) { return !(b < a); }
inline bool operator>=(const mpq_class& a, const mpq_class& b) { return !(a < b); }
inline bool operator==(const mpq_class& a, long b) { return mpq_cmp_si(a.get_mpq_t(), b, 1) == 0; }
inline bool operator!=(const mpq_class& a, long b) { return mpq_cmp_si(a.get_mpq_t(), b, 1) != 0; }
inline bool operator<(const mpq_class& a, long b) { return mpq_cmp_si(a.get_mpq_t(), b, 1) < 0; }
inline bool operator>(const mpq_class& a, long b) { return mpq_cmp_si(a.get_mpq_t(), b, 1) > 0; }
inline bool operator<=(const mpq_class& a, long b) { return mpq_cmp_si(a.get_mpq_t(), b, 1) <= 0; }
inline bool operator>=(const mpq_class& a, long b) { return mpq_cmp_si(a.get_mpq_t(), b, 1) >= 0; }
inline bool operator==(const mpq_class& a, int b) { return a == static_cast<long>(b); }
inline bool operator!=(const mpq_class& a, int b) { return a != static_cast<long>(b); }
inline bool operator<(const mpq_class& a, int b) { return a < static_cast<long>(b); }
inline bool operator>(const mpq_class& a, int b) { return a > static_cast<long>(b); }
inline bool operator<=(const mpq_class& a, int b) { return a <= static_cast<long>(b); }
inline bool operator>=(const mpq_class& a, int b) { return a >= static_cast<long>(b); }
