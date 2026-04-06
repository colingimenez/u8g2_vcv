//
// Arduino Print class shim for VCV Rack
//

#ifndef ABXY_VCV_PRINT_H
#define ABXY_VCV_PRINT_H

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cmath>
#include <string>

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

typedef std::string String;

class Print {
public:
    virtual ~Print() = default;

    virtual size_t write(uint8_t c) = 0;

    virtual size_t write(const uint8_t *buffer, const size_t size) {
        size_t n = 0;
        for (size_t i = 0; i < size; i++) {
            n += write(buffer[i]);
        }
        return n;
    }

    size_t write(const char *str) {
        if (str == nullptr) return 0;
        return write(reinterpret_cast<const uint8_t *>(str), strlen(str));
    }

    size_t print(const char *s) {
        if (s == nullptr) return 0;
        return write(reinterpret_cast<const uint8_t *>(s), strlen(s));
    }

    size_t print(const char c) {
        return write(static_cast<uint8_t>(c));
    }

    size_t print(const int n, int const base = DEC) {
        if (base == DEC && n < 0) {
            const size_t t = write('-');
            return t + printNumber(static_cast<unsigned long>(-n), DEC);
        }
        return printNumber(static_cast<unsigned long>(n), base);
    }

    size_t print(const unsigned int n, const int base = DEC) {
        return printNumber(n, base);
    }

    size_t print(const long n, const int base = DEC) {
        if (base == DEC && n < 0) {
            const size_t t = write('-');
            return t + printNumber(static_cast<unsigned long>(-n), DEC);
        }
        return printNumber(static_cast<unsigned long>(n), base);
    }

    size_t print(const unsigned long n, const int base = DEC) {
        return printNumber(n, base);
    }

    size_t print(const double n, const int digits = 2) {
        return printFloat(n, digits);
    }

    size_t print(const String &s) {
        return print(s.c_str());
    }

    size_t println() {
        return write('\r') + write('\n');
    }

    size_t println(const char *s) {
        return print(s) + println();
    }

    size_t println(const char c) {
        return print(c) + println();
    }

    size_t println(const int n, const int base = DEC) {
        return print(n, base) + println();
    }

    size_t println(const unsigned int n, const int base = DEC) {
        return print(n, base) + println();
    }

    size_t println(const long n, const int base = DEC) {
        return print(n, base) + println();
    }

    size_t println(const unsigned long n, const int base = DEC) {
        return print(n, base) + println();
    }

    size_t println(const double n, const int digits = 2) {
        return print(n, digits) + println();
    }

    size_t println(const String &s) {
        return print(s) + println();
    }

private:
    size_t printNumber(unsigned long n, uint8_t base) {
        if (base < 2) base = 10;

        char buf[33];
        int i = sizeof(buf) - 1;
        buf[i] = '\0';

        if (n == 0) {
            buf[--i] = '0';
        } else {
            while (n > 0) {
                const unsigned long digit = n % base;
                buf[--i] = digit < 10
                    ? static_cast<char>('0' + digit)
                    : static_cast<char>('A' + digit - 10);
                n /= base;
            }
        }

        return print(&buf[i]);
    }

    size_t printFloat(double number, const uint8_t digits) {
        size_t n = 0;

        if (std::isnan(number)) return print("nan");
        if (std::isinf(number)) return print("inf");

        if (number < 0.0) {
            n += write('-');
            number = -number;
        }

        double rounding = 0.5;
        for (uint8_t i = 0; i < digits; i++) {
            rounding /= 10.0;
        }
        number += rounding;

        const auto int_part = static_cast<unsigned long>(number);
        double remainder = number - static_cast<double>(int_part);

        n += printNumber(int_part, 10);

        if (digits > 0) {
            n += write('.');
            for (uint8_t i = 0; i < digits; i++) {
                remainder *= 10.0;
                const auto digit = static_cast<unsigned int>(remainder);
                n += write(static_cast<uint8_t>('0' + digit));
                remainder -= digit;
            }
        }

        return n;
    }
};

#endif //ABXY_VCV_PRINT_H
