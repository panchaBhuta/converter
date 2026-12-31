
// test S2T round-trip conversion for floating-point-types


#include <iostream>
#include <cmath>
#include <typeinfo>
#include <type_traits>
#include <limits>
#include <algorithm>
#include <functional>
#include <iterator>
#include <cassert>

#include <vector>
#include <string>

#include <converter/converter.h>
#include <commonUtils/disable_msvc_popups.h>
#include <specializedTypes/case_insensitive_string.h>

#include "unittest.h"
#include "utilities.h"



using namespace converter;






template <c_floating_point T,
          Str2TnConversionProcess S2T_PROCESS, size_t IDX_ERR_HANDLER>
    requires ( IDX_ERR_HANDLER  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
void conversionFP_S2T_iE(const std::string& strVal, const T& expVal,
                         const std::string& filePath, int lineNo)
{
  constexpr Str2TnErrorHandler ERR_HANDLER =
          DefaultStr2Tn<T>::validErrorHandlers()[IDX_ERR_HANDLER];

  T val{0};

  if constexpr (ERR_HANDLER != Str2TnErrorHandler::VARIANT_VAL)
  {
    val =
        ConvertFromStr<T, S2T_PROCESS, ERR_HANDLER>::ToVal(strVal);
  } else {
    const auto converted =
        ConvertFromStr<T, S2T_PROCESS, ERR_HANDLER>::ToVal(strVal);
    unittest::ExpectEqual2(size_t,      converted.index(), 0);

    val = std::get<T>(converted);
  }

//  conversionFP_S2T_E_iT2S<T, S2T_PROCESS, ERR_HANDLER, 0>(strVal, val, filePath, lineNo);
  unittest::ExpectEqual2(T, val, expVal);

  if constexpr ( (IDX_ERR_HANDLER+1)  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
  {
    conversionFP_S2T_iE<T, S2T_PROCESS, (IDX_ERR_HANDLER+1)>(strVal, val, filePath, lineNo);
  }
}

template <c_floating_point T, size_t IDX_S2T_PROCESS>
    requires ( IDX_S2T_PROCESS < DefaultStr2Tn<T>::validConversionProcesses().size() )
void conversionFP_iS2T(const std::string& strVal,
                       const T& expVal_fromChars, const T& expVal_S2N, const T& expVal_stringStream,
                       const std::string& filePath, int lineNo)
{
  constexpr Str2TnConversionProcess S2T_PROCESS =
          DefaultStr2Tn<T>::validConversionProcesses()[IDX_S2T_PROCESS];

  if constexpr ( ! ( S2T_PROCESS == Str2TnConversionProcess::FROM_CHARS ||
                     S2T_PROCESS == Str2TnConversionProcess::S2N        ||
                     S2T_PROCESS == Str2TnConversionProcess::STRINGSTREAM
                   )
               )
  {
    std::cout << "missing unit-test for Str2TnConversionProcess[" << S2T_PROCESS << "]\n";
    assert(false);
    //static_assert(always_false<T>::value, "Unsupported ERROR-HANDLER for FP-conversion");
  }

  const T expVal = (   S2T_PROCESS == Str2TnConversionProcess::FROM_CHARS    ?  expVal_fromChars     :
                     ( S2T_PROCESS == Str2TnConversionProcess::S2N           ?  expVal_S2N           : expVal_stringStream )
                   );

  conversionFP_S2T_iE  <T, S2T_PROCESS, 0 >
                          (strVal, expVal, filePath, lineNo);

  if constexpr ( (IDX_S2T_PROCESS+1)  <  DefaultStr2Tn<T>::validConversionProcesses().size() )
  {
    conversionFP_iS2T  <T, (IDX_S2T_PROCESS+1) >
                         (strVal,
                          expVal_fromChars, expVal_S2N, expVal_stringStream,
                          filePath, lineNo);
  }
}

template <c_floating_point T >
void conversionFP_Precision_S2T(const std::string& strVal,
                                const T& expVal_fromChars, const T& expVal_S2N, const T& expVal_stringStream,
                                const std::string& filePath, int lineNo)
{
  std::cout << "*****************************************************************  conversionFP_Precision_S2T\n";
  std::cout << "S2T : S2T_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultStr2Tn<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;
  std::cout << "S2T : ERR_HANDLER for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validErrorHandlers().size() ; ++i) std::cout << DefaultStr2Tn<T>::validErrorHandlers()[i] << ", ";
  std::cout << std::endl;

  std::cout << ".................................................................\n";

  conversionFP_iS2T<T, 0>(strVal,
                          expVal_fromChars, expVal_S2N, expVal_stringStream,
                          filePath, lineNo);
}

template <c_floating_point T >
void conversionFP_Precision_S2T(const std::string& strVal, const T& expVal,
                                const std::string& filePath, int lineNo)
{
  conversionFP_Precision_S2T<T>(strVal, expVal, expVal, expVal, filePath, lineNo);
}







int main()
{
#if defined(_MSC_VER)
  commonUtils::disable_msvc_popups();  // failed assert() generates popus in msvc
#endif

  int rv = 0;
  try {

    conversionFP_Precision_S2T<float>      ("1", 1.0F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<double>     ("1", 1.0 ,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<long double>("1", 1.0L,  __FILE__, __LINE__);

    conversionFP_Precision_S2T<float>      ("-1", -1.0F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<double>     ("-1", -1.0,   __FILE__, __LINE__);
    conversionFP_Precision_S2T<long double>("-1", -1.0L,  __FILE__, __LINE__);

    /*
     *  assert(f_8589973000 == 8589973504.0F);   ->  8589973000 is 10 digits
     *  Nine significant decimal digits are sufficient to convert any float value
     *  to a decimal representation and then back to the exact same float value.
     *
     *  However, the decimal representation may differ from the number originally
     *  written in the source code, because the compiler may have rounded that
     *  number when storing it as a float.
     */
    const float f_8589973000 = 8589973000.0F;
    assert(f_8589973000 == 8589973504.0F);  // float saves a distorted value as its std::numeric_limits<T>::max_digits10 = 9
    conversionFP_Precision_S2T<float>      ("8589973504", 8589973000.0F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<float>      ("8589973000", 8589973000.0F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<double>     ("8589973000", 8589973000.0 ,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<long double>("8589973000", 8589973000.0L,  __FILE__, __LINE__);

    const float f_8_589973e9F = 8.589973e9F;
    assert(f_8_589973e9F == 8589973504.0F);  // float saves a distorted value as its std::numeric_limits<T>::max_digits10 = 9
    conversionFP_Precision_S2T<float>      ("8589973504", 8.589973e9F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<float>      ("8.589973e9", 8.589973e9F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<double>     ("8.589973e9", 8.589973e9 ,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<long double>("8.589973e9", 8.589973e9L,  __FILE__, __LINE__);

    const float f_n8_589973e9F = -8.589973e9F;
    assert(f_n8_589973e9F == -8589973504.0F);  // float saves a distorted value as its std::numeric_limits<T>::max_digits10 = 9
    conversionFP_Precision_S2T<float>      ("-8589973504", -8.589973e9F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<float>      ("-8.589973e9", -8.589973e9F,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<double>     ("-8.589973e9", -8.589973e9 ,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<long double>("-8.589973e9", -8.589973e9L,  __FILE__, __LINE__);

    // float.precision = 9
    const float f_1_123456789 = 1.123456789F;
    assert(f_1_123456789 == 1.12345684F);
    conversionFP_Precision_S2T<float>      ("1.123456789", 1.123456789F,  __FILE__, __LINE__);
    // double.precision = 17
    conversionFP_Precision_S2T<double>     ("2.1234567890123456789" , 2.1234567890123456789 ,  __FILE__, __LINE__);
    // long_double.precision = 17 / 21 / 36
    const std::string str_3_39digits{"3.123456789012345678901234567890123456789"};
          long double ld_3_xxdigits = 3.123456789012345678901234567890123456789L;
    if constexpr (precision_Str2T<long double>() == 15)
    {
      //assert(ld_3_xxdigits == 3.12345678901234567889L);
    } else if constexpr (precision_Str2T<long double>() == 18) {
      //assert(ld_3_xxdigits == 3.12345678901234567890123456788999983L);
    } else {
      //assert(ld_3_xxdigits == 3.123456789012345678901234567890123456789L);
    }

    {
      // temporary code : delete later
      const std::string input =
          "3.123456789012345678901234567890123456789";

      const long double literal =
          3.123456789012345678901234567890123456789L;

      std::cout << "Literal      : " << literal << '\n';
      if constexpr( c_isFromCharsSupported<long double> )
      {
        long double fromCharsValue{};
        std::from_chars(
            input.data(),
            input.data() + input.size(),
            fromCharsValue
        );
        std::cout << "FROM_CHARS   : " << fromCharsValue << '\n';
      }

      const long double s2nValue = std::stold(input);

      long double streamValue{};
      std::istringstream iss(input);
      iss >> streamValue;

      std::cout << std::setprecision(
          std::numeric_limits<long double>::max_digits10
      );

      std::cout << "S2N          : " << s2nValue << '\n';
      std::cout << "STRINGSTREAM : " << streamValue << '\n';
    }

#if defined(_WIN32) && defined(__GNUC__) && !defined(__clang__)
      // Compiling for Windows using G++ (e.g., MinGW-w64)
    conversionFP_Precision_S2T<long double>
        ("3.123456789012345678901234567890123456789",
          3.123456789012345691031L, ld_3_xxdigits,  ld_3_xxdigits,  __FILE__, __LINE__);
#else
    conversionFP_Precision_S2T<long double>
        ("3.123456789012345678901234567890123456789",
          ld_3_xxdigits,  __FILE__, __LINE__);
#endif

    //conversionFP_Precision_S2T<float>      ("9007199254740993", 9007199254740993.0F,  __FILE__, __LINE__);
    const double d_900719925474099x = 9007199254740993.0;
    assert(d_900719925474099x == 9007199254740992.0L);
    conversionFP_Precision_S2T<double>     ("9007199254740992", 9007199254740993.0 ,  __FILE__, __LINE__);
    conversionFP_Precision_S2T<double>     ("9007199254740993", 9007199254740993.0 ,  __FILE__, __LINE__);
    const long double ld_900719925474099x = 9007199254740993.0L;
    const std::string str_900719925474099x{"9007199254740993"};
    std::cout << "long double : 9007199254740993 -> " << ld_900719925474099x
              << " : precison/max_digits10 = "
              << precision_T2Str<long double>() << std::endl;
    if constexpr (precision_T2Str<long double>() < 21)
    {
      //assert(ld_900719925474099x == 9007199254740993.0L);
    }
#if defined(_WIN32) && defined(__GNUC__) && !defined(__clang__)
      // Compiling for Windows using G++ (e.g., MinGW-w64)
    conversionFP_Precision_S2T<long double>
        ("9007199254740993",
          9007199254740992.0L, 9007199254740993.0L, 9007199254740993.0L,  __FILE__, __LINE__);
#else
    conversionFP_Precision_S2T<long double>
        ("9007199254740993",
          9007199254740993.0L,  __FILE__, __LINE__);
#endif

  } catch (const std::exception& ex) {
    std::cout << "Test Failed : err-msg : " << ex.what() << std::endl;
    rv = 1;
  }

  return rv;
}
