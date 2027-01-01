
// test S2T2S round-trip conversion for floating-point-types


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




template <c_floating_point T,
          Str2TnConversionProcess S2T_PROCESS, Str2TnErrorHandler ERR_HANDLER,
          Tn2StrConversionProcess T2S_PROCESS>
void testRoundTripS2T2S(const std::string& strOriginal, const T& conVal,
                        const std::string& filePath, int lineNo)
{
  const std::string strRecovered = ConvertFromVal<T, T2S_PROCESS>::ToStr(conVal);

  //unittest::ExpectEqual2(std::string, strRecovered, strOriginal);
  unittest::ExpectT2SEqivalance2(T, strRecovered, strOriginal, precision_Str2T<T>());
}






template <c_floating_point T,
          Str2TnConversionProcess S2T_PROCESS, Str2TnErrorHandler ERR_HANDLER,
          size_t IDX_T2S_PROCESS>
    requires ( IDX_T2S_PROCESS < DefaultTn2Str<T>::validConversionProcesses().size() )
void conversionFP_S2T_E_iT2S(const std::string& strVal, const T& val,
                             const std::string& filePath, int lineNo)
{
  constexpr Tn2StrConversionProcess T2S_PROCESS =
        DefaultTn2Str<T>::validConversionProcesses()[IDX_T2S_PROCESS];

  testRoundTripS2T2S<T, S2T_PROCESS, ERR_HANDLER, T2S_PROCESS>(strVal, val, filePath, lineNo);

  if constexpr ( (IDX_T2S_PROCESS + 1) < DefaultTn2Str<T>::validConversionProcesses().size() )
  {
    conversionFP_S2T_E_iT2S<T, S2T_PROCESS, ERR_HANDLER, (IDX_T2S_PROCESS+1) >(strVal, val, filePath, lineNo);
  }
}


template <c_floating_point T,
          Str2TnConversionProcess S2T_PROCESS, size_t IDX_ERR_HANDLER>
    requires ( IDX_ERR_HANDLER  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
void conversionFP_S2T_iE(const std::string& strVal,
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

  conversionFP_S2T_E_iT2S<T, S2T_PROCESS, ERR_HANDLER, 0>(strVal, val, filePath, lineNo);

  if constexpr ( (IDX_ERR_HANDLER+1)  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
  {
    conversionFP_S2T_iE<T, S2T_PROCESS, (IDX_ERR_HANDLER+1)>(strVal, filePath, lineNo);
  }
}

template <c_floating_point T, size_t IDX_S2T_PROCESS>
    requires ( IDX_S2T_PROCESS < DefaultStr2Tn<T>::validConversionProcesses().size() )
void conversionFP_iS2T(const std::string& strVal, const std::string& filePath, int lineNo)
{
  constexpr Str2TnConversionProcess S2T_PROCESS =
          DefaultStr2Tn<T>::validConversionProcesses()[IDX_S2T_PROCESS];

  conversionFP_S2T_iE  <T, S2T_PROCESS, 0 >(strVal, filePath, lineNo);

  if constexpr ( (IDX_S2T_PROCESS+1)  <  DefaultStr2Tn<T>::validConversionProcesses().size() )
  {
    conversionFP_iS2T  <T, (IDX_S2T_PROCESS+1) >(strVal, filePath, lineNo);
  }
}

template <c_floating_point T >
void conversionFP_RoundTripCheck_S2T2S(const std::string& strVal, const std::string& filePath, int lineNo)
{
  std::cout << "*****************************************************************  conversionFP_RoundTripCheck_S2T2S\n";
  std::cout << "S2T : S2T_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultStr2Tn<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;
  std::cout << "S2T : ERR_HANDLER for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validErrorHandlers().size() ; ++i) std::cout << DefaultStr2Tn<T>::validErrorHandlers()[i] << ", ";
  std::cout << std::endl;

  std::cout << std::endl;
  std::cout << "T2S : T2S_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultTn2Str<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultTn2Str<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;

  std::cout << ".................................................................\n";

  conversionFP_iS2T<T, 0>(strVal, filePath, lineNo);
}







int main()
{
#if defined(_MSC_VER)
  commonUtils::disable_msvc_popups();  // failed assert() generates popus in msvc
#endif

  int rv = 0;
  try {

    conversionFP_RoundTripCheck_S2T2S<float>      ("1",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<double>     ("1",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<long double>("1",  __FILE__, __LINE__);

    conversionFP_RoundTripCheck_S2T2S<float>      ("8.589973e9",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<double>     ("8.589973e9",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<long double>("8.589973e9",  __FILE__, __LINE__);

    conversionFP_RoundTripCheck_S2T2S<float>      ("-1",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<double>     ("-1",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<long double>("-1",  __FILE__, __LINE__);

    conversionFP_RoundTripCheck_S2T2S<float>      ("-8.589973e9",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<double>     ("-8.589973e9",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<long double>("-8.589973e9",  __FILE__, __LINE__);

    conversionFP_RoundTripCheck_S2T2S<float>      ("1.123456789",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<double>     ("2.1234567890123456789" ,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<long double>("3.123456789012345678901234567890",  __FILE__, __LINE__);

    //conversionFP_RoundTripCheck_S2T2S<float>      ("9007199254740993F",  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<double>     ("9007199254740993" ,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_S2T2S<long double>("9007199254740993",  __FILE__, __LINE__);

  } catch (const std::exception& ex) {
    std::cout << "Test Failed : err-msg : " << ex.what() << std::endl;
    rv = 1;
  }

  return rv;
}
