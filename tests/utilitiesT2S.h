#pragma once


#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>
#include <limits>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <typeinfo>



#include <converter/_compilerWorkAround.h>

#include "unittest.h"


#define ExpectT2SEqivalance(t, a, b) ExpectT2SEqivalanceFun<t>(a, b, #a, #b, filePath, lineNo)
#define ExpectT2SEqivalance2(t, a, b, precision) ExpectT2SEqivalanceFun<t>(a, b, #a, #b, filePath, lineNo, precision)



namespace unittest
{

  // Compare the numeric values represented by the decimal strings using relative tolerance.
  template<std::floating_point T>
  bool numericCompareT2Sresult(
      const std::string& result,
      const std::string& expected)
  {
    if (result.empty() || expected.empty())
      return false;

    auto parse = [](const std::string& str, T& value) -> bool
    {
      char* end = nullptr;

      value = std::strtold(str.c_str(), &end);

      return end != str.c_str() && *end == '\0';
    };

    T resultValue{};
    T expectedValue{};

    if (!parse(result, resultValue) ||
        !parse(expected, expectedValue))
    {
      return false;
    }

    std::stringstream ss;
    ss << std::setprecision(converter::precision_T2Str<T>());
    ss << "numericCompareT2Sresult<" << specializedTypes::get_name<T>() << ">(...)\n";
    std::cout << "       resultValue = ";
    std::cout.width(40);
    ss << resultValue << "\n";
    std::cout << "     expectedValue = ";
    std::cout.width(40);
    ss << expectedValue << "\n";
    std::cout << ss.str();

    // Handle NaN.
    if (std::isnan(resultValue) || std::isnan(expectedValue))
      return std::isnan(resultValue) && std::isnan(expectedValue);

    return resultValue == expectedValue;
  }

  // Compare the numeric values represented by the decimal strings using relative tolerance.
  template<std::floating_point T>
  bool numericCompareT2SresultPrecision(
      const std::string& result,
      const std::string& expected,
      const size_t precision = converter::precision_T2Str<T>())
  {
    if (precision == 0 || result.empty() || expected.empty())
      return false;

    auto parse = [](const std::string& str, T& value) -> bool
    {
      char* end = nullptr;

      value = std::strtold(str.c_str(), &end);

      return end != str.c_str() && *end == '\0';
    };

    T resultValue{};
    T expectedValue{};

    if (!parse(result, resultValue) ||
        !parse(expected, expectedValue))
    {
      return false;
    }

    // Handle NaN.
    if (std::isnan(resultValue) || std::isnan(expectedValue))
      return std::isnan(resultValue) && std::isnan(expectedValue);


    // Relative tolerance calculation

    // Handle infinity.
    if (std::isinf(resultValue) || std::isinf(expectedValue))
      return resultValue == expectedValue;

    // Relative tolerance corresponding to the requested
    // number of significant decimal digits.
    const long double tolerance =
        0.5L * std::pow(10.0L, 1.0L - static_cast<long double>(precision));

    const long double difference =
        std::fabs(resultValue - expectedValue);

    const long double scale =
        std::max(std::fabs(resultValue), std::fabs(expectedValue));

    // Handle zero separately.
    if (scale == 0.0L)
    {
      return std::signbit(resultValue) ==
             std::signbit(expectedValue);
    }

    return difference <= tolerance * scale;
  }



  //  Compare decimal representations at the specified significant-digit precision.
  template<std::floating_point T>
  bool stringCompareT2Sresult(   // ExpectT2SEqivalance
      const std::string& result,
      const std::string& expected,
      const size_t precision = converter::precision_T2Str<T>())
  {
    struct Decimal
    {
      bool negative = false;
      std::string digits{""};
      std::int64_t exponent = 0;
    };

    auto normalise = [](std::string_view input, Decimal& output) -> bool
    {
        if (input.empty())
          return false;

        size_t pos = 0;

        /* Handle sign. */
        if (input[pos] == '+' || input[pos] == '-')
        {
          output.negative = (input[pos] == '-');

          if (++pos == input.size())
            return false;
        }

        std::string digits;
        size_t integerDigits = 0;
        bool decimalPointFound = false;
        bool digitFound = false;

        /* Extract mantissa digits. */
        for (; pos < input.size(); ++pos)
        {
          const char ch = input[pos];

          if (ch >= '0' && ch <= '9')
          {
            digits += ch;
            digitFound = true;

            if (!decimalPointFound)
              ++integerDigits;
          }
          else if (ch == '.')
          {
            if (decimalPointFound)
              return false;

            decimalPointFound = true;
          }
          else
          {
            break;
          }
        }

        if (!digitFound)
          return false;

        /* Extract optional exponent. */
        std::int64_t exponent = 0;

        if (pos < input.size())
        {
          if (input[pos] != 'e' && input[pos] != 'E')
            return false;

          ++pos;

          bool exponentNegative = false;

          if (pos < input.size() &&
              (input[pos] == '+' || input[pos] == '-'))
          {
            exponentNegative = (input[pos] == '-');
            ++pos;
          }

          if (pos == input.size())
            return false;

          for (; pos < input.size(); ++pos)
          {
            const char ch = input[pos];

            if (ch < '0' || ch > '9')
              return false;

            const int digit = ch - '0';

            if (exponent > (INT64_MAX - digit) / 10)
              return false;

            exponent = exponent * 10 + digit;
          }

          if (exponentNegative)
            exponent = -exponent;
        }

      /* Locate first non-zero digit. */
      const size_t firstNonZero = digits.find_first_not_of('0');

      /* Handle zero separately. */
      if (firstNonZero == std::string::npos)
      {
        output.digits = "0";
        output.exponent = 0;
        return true;
      }

      /*
       * Effective exponent:
       *
       * Number of integer digits
       * - position of first non-zero digit
       * - 1
       * + explicit exponent
       */
      const auto decimalExponent =
          static_cast<std::int64_t>(integerDigits)
          - static_cast<std::int64_t>(firstNonZero)
          - 1 + exponent;

      output.digits = digits.substr(firstNonZero);
      output.exponent = decimalExponent;

      return true;
    };

    auto roundDecimal = [](Decimal& value, size_t _precision)
    {
      if (value.digits == "0" ||
          value.digits.size() <= _precision)
        return;

      const bool roundUp =
        value.digits[_precision] >= '5';

      value.digits.resize(_precision);

      if (!roundUp)
        return;

      /* Propagate rounding carry. */
      size_t pos = _precision;

      while (pos > 0)
      {
        --pos;

        if (value.digits[pos] < '9')
        {
          ++value.digits[pos];
          return;
        }

        value.digits[pos] = '0';
      }

      /*
       * Carry overflow:
       *
       * 999 -> 1000
       *
       * Normalise as:
       * digits   = 100
       * exponent = exponent + 1
       */
      value.digits[0] = '1';
      ++value.exponent;
    };


    if (precision == 0)
      return false;

    Decimal lhs;
    Decimal rhs;

    if (!normalise(result, lhs) ||
        !normalise(expected, rhs))
      return false;

    roundDecimal(lhs, precision);
    roundDecimal(rhs, precision);

    /* Compare signs. */
    if (lhs.digits != "0" && rhs.digits != "0" &&
        lhs.negative != rhs.negative)
      return false;

    /* Compare zero. */
    if (lhs.digits == "0" || rhs.digits == "0")
      return lhs.digits == "0" && rhs.digits == "0";

    /* Compare decimal exponents. */
    if (lhs.exponent != rhs.exponent)
      return false;

    /*
     * Compare significant digits character by character.
     * Missing trailing digits are treated as zero.
     */
    for (size_t i = 0; i < precision; ++i)
    {
      const char lhsDigit =
        i < lhs.digits.size() ? lhs.digits[i] : '0';

      const char rhsDigit =
        i < rhs.digits.size() ? rhs.digits[i] : '0';

      if (lhsDigit != rhsDigit)
        return false;
    }

    return true;
  }


  template<std::floating_point T>
  inline void ExpectT2SEqivalanceFun(const std::string& pTest, const std::string& pRef,
                                     const std::string& testName, const std::string& refName,
                                     const std::string& filePath, int lineNo,
                                     size_t precision = converter::precision_T2Str<T>())
  {
    if (! stringCompareT2Sresult<T>(pTest, pRef, precision))
    {
      std::stringstream ss;
      ss << std::setprecision(precision);
      ss << detail::FileName(filePath) << ":" << std::to_string(lineNo);
      ss << " ExpectT2SEqivalanceFun: stringCompareT2Sresult mismatch: " << testName << " != " << refName << std::endl;
      ss << testName << " = '" << pTest << "'" << std::endl;
      ss << refName << " = '"  << pRef  << "'" << std::endl;
      ss << "precision = '"  << precision  << "'" << std::endl;
      std::cout << ss.str();

      throw std::runtime_error(ss.str());

      /*
      special case where this particular branch-of-code gets visited
      github : runner log for windows-msvc
      ....................................

      For double, precision is 17.

      Both strings already contain 17 significant digits:
      1.7976931348623157
      1.7976931348623158
                       ^

      They differ in their decimal representation, but both convert back to the same binary64 value.

      This is not evidence that std::to_chars() has produced an incorrect floating-point result.

      Rather, the problem is that the test currently expects a particular decimal spelling.

      github : runner log for windows-msvc
      ------------------------------------
      8: testFloatingPointBoundary :: T2S :: std::numeric_limits<T>::lowest()
      8: T2S : CONV_PROCESS for type [float] : TO_CHARS, STRINGSTREAM, 
      ....
      8: T2S : CONV_PROCESS for type [double] : TO_CHARS, STRINGSTREAM, 
      8: trace :: return_type ConvertFromVal< T = [double], Tn2StrConversionProcess::TO_CHARS >::ToStr('-1.79769e+308') :: file:include\converter\_convertT2Str.h:499
      8: T2S diagnostic: type=double process=TO_CHARS value=-0x1.fffffffffffffp+1023 valConStr='-1.7976931348623157e+308' expectedStr='-1.7976931348623158e+308'
      8: D:\a\converter\converter\tests\testFloatingPointBoundary.cpp:424 ExpectT2SEqivalanceFun: stringCompareT2Sresult mismatch: valConStr != expStr
      8: valConStr = '-1.7976931348623157e+308'
      8: expStr = '-1.7976931348623158e+308'
      8: precision = '17'
       */

      //if (! numericCompareT2SresultPrecision<T>(pTest, pRef, precision))
      /*
      if (! numericCompareT2Sresult<T>(pTest, pRef))
      {
        ss << " ExpectT2SEqivalanceFun: numericCompareT2Sresult ALSO FAILED: " << testName << " != " << refName << std::endl;

        throw std::runtime_error(ss.str());
      }
      */
    }
  }




}

