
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



using namespace converter;


#define ExpectEqual2(t, a, b) ExpectEqualFun<t>(a, b, #a, #b, filePath, lineNo)
#define ExpectTrue2(a) ExpectTrueFun(a, #a, filePath, lineNo)



template <c_floating_point T,
          Tn2StrConversionProcess T2S_PROCESS,
          Str2TnConversionProcess S2T_PROCESS, Str2TnErrorHandler ERR_HANDLER>
void testRoundTripT2S2T(const T& original, const std::string& strVal,
                        const std::string& filePath, int lineNo)
{
  if constexpr (ERR_HANDLER != Str2TnErrorHandler::VARIANT_VAL)
  {
    const auto recovered =
        ConvertFromStr<T, S2T_PROCESS, ERR_HANDLER>::ToVal(strVal);

    unittest::ExpectEqual2(T, recovered, original);
  } else {
    const auto recovered =
        ConvertFromStr<T, S2T_PROCESS, ERR_HANDLER>::ToVal(strVal);
    unittest::ExpectEqual2(size_t,      recovered.index(), 0);

    unittest::ExpectEqual2(T, std::get<0>(recovered), original);
    unittest::ExpectEqual2(T, std::get<T>(recovered), original);
  }
}




template <c_floating_point T, Tn2StrConversionProcess T2S_PROCESS,
          Str2TnConversionProcess S2T_PROCESS, size_t IDX_ERR_HANDLER>
    requires ( IDX_ERR_HANDLER  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
void conversionFP_T2S_S2T_iE(const T& val, const std::string& strVal,
                             const std::string& filePath, int lineNo)
{
  constexpr Str2TnErrorHandler ERR_HANDLER =
          DefaultStr2Tn<T>::validErrorHandlers()[IDX_ERR_HANDLER];

  testRoundTripT2S2T<T, T2S_PROCESS,
                        S2T_PROCESS, ERR_HANDLER>(val, strVal, filePath, lineNo);

  if constexpr ( (IDX_ERR_HANDLER+1)  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
  {
    conversionFP_T2S_S2T_iE<T, T2S_PROCESS,
                               S2T_PROCESS, (IDX_ERR_HANDLER+1)>(val, strVal, filePath, lineNo);
  }
}



template <c_floating_point T, Tn2StrConversionProcess T2S_PROCESS, size_t IDX_S2T_PROCESS>
    requires ( IDX_S2T_PROCESS < DefaultStr2Tn<T>::validConversionProcesses().size() )
void conversionFP_T2S_iS2T(const T& val, const std::string& strVal,
                           const std::string& filePath, int lineNo)
{
  constexpr Str2TnConversionProcess S2T_PROCESS =
          DefaultStr2Tn<T>::validConversionProcesses()[IDX_S2T_PROCESS];

  conversionFP_T2S_S2T_iE<T, T2S_PROCESS, S2T_PROCESS, 0>(val, strVal, filePath, lineNo);

  if constexpr ( (IDX_S2T_PROCESS+1)  <  DefaultStr2Tn<T>::validConversionProcesses().size() )
  {
    conversionFP_T2S_iS2T<T, T2S_PROCESS, (IDX_S2T_PROCESS+1) >(val, strVal, filePath, lineNo);
  }
}


template <c_floating_point T, size_t IDX_T2S_PROCESS>
    requires ( IDX_T2S_PROCESS < DefaultTn2Str<T>::validConversionProcesses().size() )
void conversionFP_iT2S(const T& val, const std::string& filePath, int lineNo)
{
  constexpr Tn2StrConversionProcess T2S_PROCESS =
        DefaultTn2Str<T>::validConversionProcesses()[IDX_T2S_PROCESS];

  const std::string strVal = ConvertFromVal<T, T2S_PROCESS>::ToStr(val);
  //unittest::ExpectEqual2(std::string, strVal, vStr);

  conversionFP_T2S_iS2T  <T, T2S_PROCESS, 0 >(val, strVal, filePath, lineNo);

  if constexpr ( (IDX_T2S_PROCESS + 1) < DefaultTn2Str<T>::validConversionProcesses().size() )
  {
    conversionFP_iT2S  <T, (IDX_T2S_PROCESS+1) >(val, filePath, lineNo);
  }
}

template <c_floating_point T >
void conversionFP_RoundTripCheck_T2S2T(const T& val, const std::string& filePath, int lineNo)
{
  std::cout << "*****************************************************************\n";
  std::cout << "T2S : CONV_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultTn2Str<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultTn2Str<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;

  std::cout << std::endl;
  std::cout << "S2T : CONV_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultStr2Tn<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;
  std::cout << "S2T : ERR_HANDLER for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validErrorHandlers().size() ; ++i) std::cout << DefaultStr2Tn<T>::validErrorHandlers()[i] << ", ";
  std::cout << std::endl;
  std::cout << "................................................................\n";

  conversionFP_iT2S<T, 0>(val, filePath, lineNo);
}







int main()
{
#if defined(_MSC_VER)
  commonUtils::disable_msvc_popups();  // failed assert() generates popus in msvc
#endif

  int rv = 0;
  try {

    conversionFP_RoundTripCheck_T2S2T<float>      (1.0F,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<double>     (1.0 ,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<long double>(1.0L,  __FILE__, __LINE__);

    conversionFP_RoundTripCheck_T2S2T<float>      (8.589973e9F,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<double>     (8.589973e9 ,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<long double>(8.589973e9L,  __FILE__, __LINE__);

    conversionFP_RoundTripCheck_T2S2T<float>      (1.123456789F,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<double>     (2.1234567890123456789 ,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<long double>(3.123456789012345678901L,  __FILE__, __LINE__);

    //conversionFP_RoundTripCheck_T2S2T<float>      (9007199254740993F,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<double>     (9007199254740993 ,  __FILE__, __LINE__);
    conversionFP_RoundTripCheck_T2S2T<long double>(9007199254740993L,  __FILE__, __LINE__);

  } catch (const std::exception& ex) {
    std::cout << "Test Failed : err-msg : " << ex.what() << std::endl;
    rv = 1;
  }

  return rv;
}
