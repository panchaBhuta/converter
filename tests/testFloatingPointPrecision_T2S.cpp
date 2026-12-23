
// test T2S2T round-trip conversion for floating-point-types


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
#include "utilitiesT2S.h"



using namespace converter;



template <c_floating_point T, size_t IDX_T2S_PROCESS>
    requires ( IDX_T2S_PROCESS < DefaultTn2Str<T>::validConversionProcesses().size() )
void conversionFP_iT2S(const T& val, const std::string& expStrVal,
                       const std::string& filePath, int lineNo)
{
  constexpr Tn2StrConversionProcess T2S_PROCESS =
        DefaultTn2Str<T>::validConversionProcesses()[IDX_T2S_PROCESS];

  const std::string strVal = ConvertFromVal<T, T2S_PROCESS>::ToStr(val);

  //unittest::ExpectEqual2(std::string, strVal, expStrVal);
  unittest::ExpectT2SEqivalance(T, strVal, expStrVal);

  if constexpr ( (IDX_T2S_PROCESS + 1) < DefaultTn2Str<T>::validConversionProcesses().size() )
  {
    conversionFP_iT2S  <T, (IDX_T2S_PROCESS+1) >(val, expStrVal, filePath, lineNo);
  }
}

template <c_floating_point T >
void conversionFP_Precision_T2S(const T& val, const std::string& expStrVal,
                                const std::string& filePath, int lineNo)
{
  std::cout << "*****************************************************************  conversionFP_Precision_T2S\n";
  std::cout << "T2S : T2S_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultTn2Str<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultTn2Str<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;

  std::cout << ".................................................................\n";

  conversionFP_iT2S<T, 0>(val, expStrVal, filePath, lineNo);
}







int main()
{
#if defined(_MSC_VER)
  commonUtils::disable_msvc_popups();  // failed assert() generates popus in msvc
#endif

  int rv = 0;
  try {

    conversionFP_Precision_T2S<float>      (1.0F, "1",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<double>     (1.0 , "1",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<long double>(1.0L, "1",  __FILE__, __LINE__);

    conversionFP_Precision_T2S<float>      (-1.0F, "-1",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<double>     (-1.0 , "-1",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<long double>(-1.0L, "-1",  __FILE__, __LINE__);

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
    conversionFP_Precision_T2S<float>      (8589973000.0F , "8589973504",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<double>     (8589973000.0 , "8589973000",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<long double>(8589973000.0L, "8589973000",  __FILE__, __LINE__);

    const float f_8_589973e9F = 8.589973e9F;
    assert(f_8_589973e9F == 8589973504.0F);  // float saves a distorted value as its std::numeric_limits<T>::max_digits10 = 9
    conversionFP_Precision_T2S<float>      (8.589973e9F, "8.5899735e9",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<double>     (8.589973e9 , "8.589973e9",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<long double>(8.589973e9L, "8.589973e9",  __FILE__, __LINE__);

    const float f_n8_589973e9F = -8.589973e9F;
    assert(f_n8_589973e9F == -8589973504.0F);  // float saves a distorted value as its std::numeric_limits<T>::max_digits10 = 9
    conversionFP_Precision_T2S<float>      (-8.589973e9F, "-8.5899735e9", __FILE__, __LINE__);
    conversionFP_Precision_T2S<double>     (-8.589973e9 , "-8.589973e9",  __FILE__, __LINE__);
    conversionFP_Precision_T2S<long double>(-8.589973e9L, "-8.589973e9",  __FILE__, __LINE__);

    // float.precision = 9
    const float f_1_123456789 = 1.123456789F;
    assert(f_1_123456789 == 1.12345684F);
    conversionFP_Precision_T2S<float>      (1.123456789F, "1.12345684",  __FILE__, __LINE__);
    // double.precision = 17
    conversionFP_Precision_T2S<double>     (2.1234567890123456789012345 , "2.1234567890123456789012345",  __FILE__, __LINE__);
    // long_double.precision = 17 / 21 / 36
    const long double ld_3_39digits = 3.123456789012345678901234567890123456789L;
          std::string str_3_xxdigits{"3.123456789012345678901234567890123456789"};
    if constexpr (precision_T2Str<long double>() == 21)
    {
      //assert(ld_3_39digits == 3.12345678901234567889L);
      str_3_xxdigits = "3.12345678901234567889";
    } else if constexpr (precision_T2Str<long double>() == 36) {
      // Running on Linux ARM
      //assert(ld_3_39digits == 3.12345678901234567890123456789012347);
      str_3_xxdigits = "3.12345678901234567890123456789012347";
    } else {
      //assert(ld_3_39digits == 3.123456789012345678901234567890123456789L);
      str_3_xxdigits = "3.123456789012345678901234567890123456789";
    }
    conversionFP_Precision_T2S<long double>
        (3.123456789012345678901234567890123456789L,
         str_3_xxdigits,  __FILE__, __LINE__);

    //conversionFP_Precision_T2S<float>      (9007199254740993.0F, "9007199254740993",  __FILE__, __LINE__);
    const double d_900719925474099x = 9007199254740993.0;
    assert(d_900719925474099x == 9007199254740992.0L);
    conversionFP_Precision_T2S<double>     (9007199254740993.0 , "9007199254740992",  __FILE__, __LINE__);
    const long double ld_900719925474099x = 9007199254740993.0L;
    std::string str_900719925474099x{"9007199254740993"};
    std::cout << "long double : 9007199254740993 -> " << ld_900719925474099x
              << " : precison/max_digits10 = "
              << precision_T2Str<long double>() << std::endl;
    if constexpr (precision_T2Str<long double>() < 21)
    {
      //assert(ld_900719925474099x == 9007199254740992.0L);
      str_900719925474099x = "9007199254740992";
    }
    conversionFP_Precision_T2S<long double>
        (9007199254740993.0L,
         str_900719925474099x,  __FILE__, __LINE__);

  } catch (const std::exception& ex) {
    std::cout << "Test Failed : err-msg : " << ex.what() << std::endl;
    rv = 1;
  }

  return rv;
}
