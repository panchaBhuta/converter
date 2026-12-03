#pragma once

#include <iostream>
#include <cmath>
#include <typeinfo>
#include <algorithm>



#include "unittest.h"
//#include "utilities.h"


#define ExpectEqual2(t, a, b) ExpectEqualFun<t>(a, b, #a, #b, filePath, lineNo)
#define ExpectTrue2(a) ExpectTrueFun(a, #a, filePath, lineNo)




#define STRING2VALUECHECK( t, testID, strInput, valStrConv, valExpected,   \
                           strRoundtripActual)                             \
            checkRoundTrip_txt2Val2txt<t>(                                 \
              testID, strInput, valStrConv, valExpected,                   \
              strRoundtripActual, strInput,                                \
              __FILE__, __LINE__)


#define CHECKROUNDTRIP( t, testID, strInput, valExpected,   \
                        strRoundtripExpected)               \
            checkRoundTripConversion_txt2Val2txt<t>(        \
              testID, strInput, valExpected,                \
              strRoundtripExpected,                         \
              __FILE__, __LINE__)


namespace unittest
{
  template<typename T>
  inline std::string getTypeName();

  template<>
  inline std::string getTypeName<float>() { return "float"; }
  template<>
  inline std::string getTypeName<double>() { return "double"; }
  template<>
  inline std::string getTypeName<long double>() { return "long_double"; }

  class EndFunction
  {
    const std::string _testID;
  public:
    EndFunction(const std::string& testID) : _testID(testID) {}
    ~EndFunction() { std::cout << "----------  end of testID = " << _testID << std::endl; }
  };

  template<c_floating_point T>
  void checkRoundTrip_txt2Val2txt( const std::string& testID,
              const std::string& strInput,
              const T valStrConv, const T valExpected,
              const std::string& strRoundtripActual,
              const std::string& strRoundtripExpected,
              const std::string& filePath, int lineNo,
              int decimalPrecision = std::numeric_limits<T>::digits10,
              char decimalSeperator = '.', char currencySeperator = '_',
              bool stringent_check = true)
  {
    EndFunction endFunction(testID);

    std::cout.setf(std::ios::left, std::ios::adjustfield);
    std::cout << std::setprecision(30); //decimalPrecision + 20);

    std::cout << "#############  testID = " << testID << std::endl;
    std::cout << "decimalPrecision = " << decimalPrecision << " ?==? std::numeric_limits<"
              << getTypeName<T>() << ">::digits10 = " << std::numeric_limits<T>::digits10 << " :: "
              << (decimalPrecision==std::numeric_limits<T>::digits10 ? " (matches)" : " (WARNING ::: does not match)") << std::endl;
    std::cout << "          strInput = ";
    std::cout.width(33);
    std::cout << strInput << std::endl;
    std::cout << "        valStrConv = ";
    std::cout.width(33);
    std::cout << valStrConv <<         " :          valExpected = " << valExpected << std::endl;
    unittest::ExpectEqualFun<T>(valExpected, valStrConv, "valExpected", "valStrConv", filePath, lineNo);

    std::cout << "strRoundtripActual = ";
  //std::cout << "strCellStoreActual = ";
    std::cout.width(33);
    std::cout << strRoundtripActual << " : strRoundtripExpected = " << strRoundtripExpected << std::endl;

    if(!stringent_check)
    {
      std::cout << "####### WARNING : skipping stringent-checks" << std::endl;
      return;
    }

    if(strRoundtripExpected.compare(strRoundtripActual)!=0)
    {
      std::string _strRoundtripExpected(strRoundtripExpected);
      std::string _strRoundtripActual(strRoundtripActual);

      if( (!_strRoundtripExpected.empty()) &&
          ( _strRoundtripExpected.back() == 'f' || _strRoundtripExpected.back() == 'L' ) )
      {
        _strRoundtripExpected.pop_back();  // remove trailing 'f' or 'L' if any
      }

      if(currencySeperator != '_')
      {
        _strRoundtripExpected.erase(
            std::remove(_strRoundtripExpected.begin(), _strRoundtripExpected.end(), currencySeperator),
            _strRoundtripExpected.end());
        _strRoundtripActual.erase(
            std::remove(_strRoundtripActual.begin(), _strRoundtripActual.end(), currencySeperator),
            _strRoundtripActual.end() );
      }
      std::string::size_type decSep_expected  = _strRoundtripExpected.find(decimalSeperator);
      std::string::size_type decSep_actual    = _strRoundtripActual.find(decimalSeperator);
      if(decSep_expected != std::string::npos  && decSep_actual != std::string::npos)
      {
        std::cout << "+++++++++++++   fraction check     ++++++++++++++" << std::endl;
        // both input and round-trip-string have decimal seperator
        // for e.g.: '3.3123412e+38'
        if(decSep_expected == decSep_actual)
        {
          // floating-point number(s) of both input and round-trip-string, their fraction part in the the same magnitude range
          // for e.g.: '3.3123412e+38' the fraction part here is '3.3123412'
          std::string significantDigits_expected = _strRoundtripExpected.substr(0, static_cast<size_t>(decimalPrecision)+1); // +1 for decimal-character
          std::string significantDigits_actual   = _strRoundtripActual.substr(0, static_cast<size_t>(decimalPrecision)+1); // +1 for decimal-character

          std::cout << "significant digits check : significantDigits_expected=" << significantDigits_expected
                    << " : significantDigits_actual=" << significantDigits_actual << std::endl;
          unittest::ExpectEqualFun<std::string>(significantDigits_expected, significantDigits_actual,
                "significantDigits_expected", "significantDigits_actual", filePath, lineNo);

          std::istringstream iss_expected(_strRoundtripExpected);
          std::string exponentExpectedStr;
          bool expectedHasExponent = false;
          int expectedExponent = 0;
          if(std::getline(iss_expected, exponentExpectedStr, 'e') &&
             std::getline(iss_expected, exponentExpectedStr, 'e'))  // getline() called twice since 2nd token is exponent
          {
            expectedHasExponent = true;
            std::istringstream expExpected_iss(exponentExpectedStr);
            expExpected_iss >> expectedExponent;
          }

          std::istringstream iss_actual(_strRoundtripActual);
          std::string exponentActualStr;
          bool actualHasExponent = false;
          int actualExponent = 0;
          if(std::getline(iss_actual, exponentActualStr, 'e') &&
             std::getline(iss_actual, exponentActualStr, 'e'))  // getline() called twice since 2nd token is exponent
          {
            actualHasExponent = true;
            std::istringstream expActual_iss(exponentActualStr);
            expActual_iss >> actualExponent;
          }

          if(expectedHasExponent == actualHasExponent)
          {
            if(expectedHasExponent)
            {
              std::cout << "exponent check : expectedExponent= " << expectedExponent
                        << " : actualExponent= " << actualExponent << std::endl;
              unittest::ExpectEqualFun<int>(expectedExponent, actualExponent, "expectedExponent", "actualExponent", filePath, lineNo);
            } else {
              std::cout << "no exponent component on input and converted string" << std::endl;
            }
            return;
          } else {
            std::cout << "exponent component mismatch: _strRoundtripExpected=" << _strRoundtripExpected << std::endl;
            std::cout << "exponent component mismatch:   _strRoundtripActual=" << _strRoundtripActual << std::endl;
          }
        } else {
          std::cout << "decimal position mismatch between _strRoundtripExpected=" << _strRoundtripExpected
                    << " and _strRoundtripActual=" << _strRoundtripActual << std::endl;
        }
      } else if(decSep_expected == std::string::npos  && decSep_actual == std::string::npos) {
        std::cout << "integer significant-digits check" << std::endl;
        // both input and round-trip-string DONOT have decimal seperator
        // for e.g.: '8589973000'
        std::string significantDigits_expected = _strRoundtripExpected.substr(0, static_cast<size_t>(decimalPrecision));
        std::string significantDigits_actual = _strRoundtripActual.substr(0, static_cast<size_t>(decimalPrecision));

        unittest::ExpectEqualFun<std::string>(significantDigits_expected, significantDigits_actual,
              "significantDigits_expected", "significantDigits_actual", filePath, lineNo);
        return;
      }

      std::ostringstream ossConv;
      ossConv << std::setprecision(30); //std::numeric_limits<T>::digits10 + 20);
      ossConv << valStrConv;

      std::cout << testID << "####### WARNING :: roundtrip conversion value does not match for type=" << getTypeName<T>() << " ..." << std::endl;
      //std::cout << "      input-text{" << strRoundtripExpected      << "} -> valStrConv{" << ossConv.str() << "}" << std::endl;
      //std::cout << "         valStrConv{" << ossConv.str() << "} -> roundtrip-text{" << strRoundtripActual << "}" << std::endl;
      //std::cout << "      input-text{" << strRoundtripExpected << "} != roundtrip-text{" << strRoundtripActual << "}" << std::endl;

      //unittest::ExpectEqual(std::string, strRoundtripExpected, strRoundtripActual);
    }
  }


  template<converter::c_floating_point T,
          typename TConvertFromStr = converter::ConvertFromStr<T>,
          typename TConvertFromVal = converter::ConvertFromVal<T> >
  void checkRoundTripConversion_txt2Val2txt( const std::string& testID,
              const std::string& strInput,
              //const T valStrConv,
              const T valExpected,
              //const std::string& strRoundtripActual,
              const std::string& strRoundtripExpected,
              const std::string& filePath, int lineNo,
              int decimalPrecision = std::numeric_limits<T>::digits10,
              char decimalSeperator = '.', char currencySeperator = '_',
              bool stringent_check = true)
  {
    const T valStrConv = TConvertFromStr::ToVal(strInput);
    const std::string strRoundtripActual = TConvertFromVal::ToStr(valStrConv);
    std::cout << "#############  testID = " << testID << "   str->val->str" << std::endl;
    std::cout << "strInput = " << strInput << " -> " << " valStrConv = " << valStrConv;
    std::cout << " -> strRoundtripActual = " << strRoundtripActual << std::endl;
    checkRoundTrip_txt2Val2txt<T>(testID, strInput, valStrConv, valExpected,
          strRoundtripActual, strRoundtripExpected, filePath, lineNo,
          decimalPrecision, decimalSeperator, currencySeperator, stringent_check);
  }




  template <>
  struct SScompatible<converter::Str2TnConversionProcess> {
    inline static std::string getVal(const converter::Str2TnConversionProcess& val)
    {
      switch (val)
      {
        case converter::Str2TnConversionProcess::SPECIALIZED_IMPLEMENTATION  : return "SPECIALIZED_IMPLEMENTATION";
        case converter::Str2TnConversionProcess::FROM_CHARS                  : return "FROM_CHARS";
        case converter::Str2TnConversionProcess::S2N                         : return "S2N";
        case converter::Str2TnConversionProcess::STRINGSTREAM                : return "STRINGSTREAM";
        default                                                              : return "Str2TnConversionProcess::???";
      }
    }
  };

  template <std::size_t N>
  struct SScompatible<std::array<converter::Str2TnConversionProcess, N>> {
    inline static std::string getVal(const std::array<converter::Str2TnConversionProcess, N>& val)
    {
      std::ostringstream oss;
      oss << "array-Str2TnConversionProcess{";
      for (const converter::Str2TnConversionProcess& s2t : val)
      {
        oss << SScompatible<converter::Str2TnConversionProcess>::getVal(s2t) << ",";
      }
      oss << "}";
      return oss.str();
    }
  };


  template <>
  struct SScompatible<converter::Str2TnErrorHandler> {
    inline static std::string getVal(const converter::Str2TnErrorHandler& val)
    {
      switch (val)
      {
        case converter::Str2TnErrorHandler::QUIET_NAN     : return "QUIET_NAN";
        case converter::Str2TnErrorHandler::SIGNAL_NAN    : return "SIGNAL_NAN";
        case converter::Str2TnErrorHandler::INAPPLICABLE  : return "INAPPLICABLE";
        case converter::Str2TnErrorHandler::THROW_ERROR   : return "THROW_ERROR";
        case converter::Str2TnErrorHandler::VARIANT_VAL   : return "VARIANT_VAL";
        default                                           : return "Str2TnErrorHandler::???";
      }
    }
  };

  template <std::size_t N>
  struct SScompatible<std::array<converter::Str2TnErrorHandler, N>> {
    inline static std::string getVal(const std::array<converter::Str2TnErrorHandler, N>& val)
    {
      std::ostringstream oss;
      oss << "array-Str2TnErrorHandler{";
      for (const converter::Str2TnErrorHandler& err : val)
      {
        oss << SScompatible<converter::Str2TnErrorHandler>::getVal(err) << ",";
      }
      oss << "}";
      return oss.str();
    }
  };


  template <>
  struct SScompatible<converter::Tn2StrConversionProcess> {
    inline static std::string getVal(const converter::Tn2StrConversionProcess& val)
    {
      switch (val)
      {
        case converter::Tn2StrConversionProcess::SPECIALIZED_IMPLEMENTATION  : return "SPECIALIZED_IMPLEMENTATION";
        case converter::Tn2StrConversionProcess::TO_CHARS                    : return "TO_CHARS";
        case converter::Tn2StrConversionProcess::TO_STRING                   : return "TO_STRING";
        case converter::Tn2StrConversionProcess::STRINGSTREAM                : return "STRINGSTREAM";
        default                                                              : return "Tn2StrConversionProcess::???";
      }
    }
  };

  template <std::size_t N>
  struct SScompatible<std::array<converter::Tn2StrConversionProcess, N>> {
    inline static std::string getVal(const std::array<converter::Tn2StrConversionProcess, N>& val)
    {
      std::ostringstream oss;
      oss << "array-Tn2StrConversionProcess{";
      for (const converter::Tn2StrConversionProcess& t2s : val)
      {
        oss << SScompatible<converter::Tn2StrConversionProcess>::getVal(t2s) << ",";
      }
      oss << "}";
      return oss.str();
    }
  };




}

