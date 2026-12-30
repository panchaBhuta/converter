
// test Boundary conditions for floating-point-types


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

#include <iomanip>
#include <sstream>

#include <converter/converter.h>
#include <commonUtils/disable_msvc_popups.h>
#include <specializedTypes/case_insensitive_string.h>
#include <cfloat>

#include "unittest.h"
#include "utilities.h"
#include "utilitiesT2S.h"

#include <tests/_testSupportedConfig.h> // auto-generated file. refer :  tests/cmake/converter-tests/capabilities.cmake



using namespace converter;





#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)

#define STRINGIFY_IMPL2(y) "-" #y
#define STRINGIFY2(x) STRINGIFY_IMPL2(x)


#if defined(__APPLE__) && defined(__MACH__)
    #include <TargetConditionals.h>
    #if TARGET_OS_OSX && defined(__clang__) && defined(__apple_build_version__)
        // Compiling specifically for macOS using Apple Clang
        #define MACOS_APPLECLANG 1
    #endif
#endif

#ifndef MACOS_APPLECLANG
    #define MACOS_APPLECLANG 0
#endif

template <c_floating_point T, Str2TnConversionProcess CONV_PROCESS, Str2TnErrorHandler ERR_HANDLER >
inline void conversionFP_S2T(const std::string& vStr, const T& expVal,
                             const std::string& filePath, int lineNo)
{
  T cVal = ConvertFromStr<T , CONV_PROCESS , ERR_HANDLER>::ToVal(vStr);
  unittest::ExpectEqual2(T, cVal, expVal);

  bool isExpectedSigned  = std::signbit(expVal);
  bool isValueSigned     = std::signbit(cVal);

  unittest::ExpectEqual2(bool,      isExpectedSigned, isValueSigned);
}

template <c_floating_point T, Str2TnConversionProcess CONV_PROCESS, Str2TnErrorHandler ERR_HANDLER, size_t VARIANTIDX >
          requires ( ERR_HANDLER == Str2TnErrorHandler::QUIET_NAN ||
                     ERR_HANDLER == Str2TnErrorHandler::SIGNAL_NAN )
inline void conversionFP_S2T_C_NAN(const std::string& vStr, const T& expVal,
                                   const std::string& filePath, int lineNo)
{
  if constexpr (VARIANTIDX == 0)
  {
    conversionFP_S2T<T, CONV_PROCESS, ERR_HANDLER>(vStr, expVal, filePath, lineNo);
  } else {
    T cVal = ConvertFromStr<T , CONV_PROCESS , ERR_HANDLER>::ToVal(vStr);
    unittest::ExpectTrue2(std::isnan(cVal));
  }
}


template <c_floating_point T, Str2TnConversionProcess CONV_PROCESS, size_t VARIANTIDX >
    requires ( VARIANTIDX == 0 || VARIANTIDX == 1 || VARIANTIDX == 2 )
inline void conversionFP_S2T_C_VARIANT(const std::string& vStr, const T& variantExpVal,
                                       const std::string& filePath, int lineNo)
{
  auto cVal = ConvertFromStr<T , CONV_PROCESS , Str2TnErrorHandler::VARIANT_VAL>::ToVal(vStr);

  if constexpr (VARIANTIDX == 0)
  {
    unittest::ExpectEqual2(size_t,      cVal.index(), 0);
    unittest::ExpectEqual2(T, std::get<T>(cVal), variantExpVal);

    bool isExpectedSigned  = std::signbit(variantExpVal);
    bool isValueSigned     = std::signbit(std::get<T>(cVal));

    unittest::ExpectEqual2(bool,      isExpectedSigned, isValueSigned);
  } else {
    unittest::ExpectEqual2(size_t,      cVal.index(), 2);
    unittest::ExpectEqual2(std::string, std::get<Str2TConversionFailure>(cVal).value, vStr);
  }
}

template <c_floating_point T, Str2TnConversionProcess CONV_PROCESS, size_t VARIANTIDX >
inline void conversionFP_S2T_C_THROW_ERROR(const std::string& vStr, const T& expVal,
                                           const std::string& filePath, int lineNo)
{
  if constexpr (VARIANTIDX == 0)
  {
    conversionFP_S2T<T, CONV_PROCESS, Str2TnErrorHandler::THROW_ERROR>(vStr, expVal, filePath, lineNo);
  } else {
#if MACOS_APPLECLANG == 0
    ExpectException(ConvertFromStr<T COMMA CONV_PROCESS COMMA Str2TnErrorHandler::THROW_ERROR>::ToVal(vStr), std::out_of_range);
#else   //   MACOS_APPLECLANG == 1
    if constexpr ( CONV_PROCESS == Str2TnConversionProcess::STRINGSTREAM )
    {
      ExpectException(ConvertFromStr<T COMMA CONV_PROCESS COMMA Str2TnErrorHandler::THROW_ERROR>::ToVal(vStr), std::invalid_argument);
    } else {
      ExpectException(ConvertFromStr<T COMMA CONV_PROCESS COMMA Str2TnErrorHandler::THROW_ERROR>::ToVal(vStr), std::out_of_range);
    }
#endif
  }
}



template <c_floating_point T, Str2TnConversionProcess CONV_PROCESS, Str2TnErrorHandler ERR_HANDLER,
           size_t FROMCHARS_VARIANTIDX, size_t S2N_VARIANTIDX, size_t STRINGSTREAM_VARIANTIDX >
inline void conversionFP_S2T_C_E(const std::string& vStr, const T& valInf,
                                 const std::string& filePath, int lineNo)
{
  constexpr size_t CONV_VARIANTIDX = (   CONV_PROCESS == Str2TnConversionProcess::FROM_CHARS    ?  FROMCHARS_VARIANTIDX     :
                                       ( CONV_PROCESS == Str2TnConversionProcess::S2N           ?  S2N_VARIANTIDX           :
                                        (CONV_PROCESS == Str2TnConversionProcess::STRINGSTREAM  ?  STRINGSTREAM_VARIANTIDX  :  100)
                                       )
                                     );

  if constexpr ( CONV_VARIANTIDX == 100 )
  {
    std::cout << "missing unit-test for Str2TnConversionProcess[" << CONV_PROCESS << "]\n";
    assert(false);
    //static_assert(always_false<T>::value, "Unsupported ERROR-HANDLER for FP-conversion");
  }

  if constexpr (ERR_HANDLER == Str2TnErrorHandler::QUIET_NAN ||
                ERR_HANDLER == Str2TnErrorHandler::SIGNAL_NAN)
  {
    conversionFP_S2T_C_NAN<T, CONV_PROCESS, ERR_HANDLER, CONV_VARIANTIDX>(vStr, valInf, filePath, lineNo);
  } else if constexpr (ERR_HANDLER == Str2TnErrorHandler::VARIANT_VAL) {
    conversionFP_S2T_C_VARIANT<T, CONV_PROCESS, CONV_VARIANTIDX>(vStr, valInf, filePath, lineNo);
  } else if constexpr (ERR_HANDLER == Str2TnErrorHandler::THROW_ERROR) {
    conversionFP_S2T_C_THROW_ERROR<T, CONV_PROCESS, CONV_VARIANTIDX>(vStr, valInf, filePath, lineNo);
  } else {
    static_assert(always_false<T>::value, "Unsupported ERROR-HANDLER for FP-conversion");
  }
}

template <c_floating_point T, Str2TnConversionProcess CONV_PROCESS, size_t IDX_ERR_HANDLER,
          size_t FROMCHARS_VARIANTIDX, size_t S2N_VARIANTIDX, size_t STRINGSTREAM_VARIANTIDX >
    requires ( IDX_ERR_HANDLER  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
void conversionFP_S2T_iC_iE(const std::string& vStr, const T& valInf,
                            const std::string& filePath, int lineNo)
{
  constexpr Str2TnErrorHandler ERR_HANDLER =
          DefaultStr2Tn<T>::validErrorHandlers()[IDX_ERR_HANDLER];
  conversionFP_S2T_C_E<T,  CONV_PROCESS,  ERR_HANDLER,
                           FROMCHARS_VARIANTIDX, S2N_VARIANTIDX, STRINGSTREAM_VARIANTIDX >(vStr, valInf, filePath, lineNo);

  if constexpr ( (IDX_ERR_HANDLER+1)  <  DefaultStr2Tn<T>::validErrorHandlers().size() )
  {
    conversionFP_S2T_iC_iE<T,  CONV_PROCESS,
                               (IDX_ERR_HANDLER+1),
                               FROMCHARS_VARIANTIDX, S2N_VARIANTIDX, STRINGSTREAM_VARIANTIDX >(vStr, valInf, filePath, lineNo);
  }
}

template <c_floating_point T, size_t IDX_CONV_PROCESS,
          size_t FROMCHARS_VARIANTIDX, size_t S2N_VARIANTIDX, size_t STRINGSTREAM_VARIANTIDX >
    requires ( IDX_CONV_PROCESS  <  DefaultStr2Tn<T>::validConversionProcesses().size() )
void conversionFP_S2T_iC(const std::string& vStr, const T& valInf,
                         const std::string& filePath, int lineNo)
{
    constexpr Str2TnConversionProcess CONV_PROCESS =
            DefaultStr2Tn<T>::validConversionProcesses()[IDX_CONV_PROCESS];
    conversionFP_S2T_iC_iE<T, CONV_PROCESS, 0,
      FROMCHARS_VARIANTIDX, S2N_VARIANTIDX, STRINGSTREAM_VARIANTIDX >(vStr, valInf, filePath, lineNo);

  if constexpr ( (IDX_CONV_PROCESS+1)  <  DefaultStr2Tn<T>::validConversionProcesses().size() )
  {
    conversionFP_S2T_iC   <T, (IDX_CONV_PROCESS+1),
        FROMCHARS_VARIANTIDX, S2N_VARIANTIDX, STRINGSTREAM_VARIANTIDX >(vStr, valInf, filePath, lineNo);
  }
}


template <c_floating_point T,
          size_t FROMCHARS_VARIANTIDX = 0, size_t S2N_VARIANTIDX = 0, size_t STRINGSTREAM_VARIANTIDX = 0 >
    requires ( STRINGSTREAM_VARIANTIDX == 0 || STRINGSTREAM_VARIANTIDX == 2 )
void conversionFP_BoundaryCheck_S2T(const std::string& vStr, const T& valInf,
                                    const std::string& filePath, int lineNo)
{
  std::cout << std::endl;
  std::cout << "S2T : CONV_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultStr2Tn<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;
  std::cout << "S2T : ERR_HANDLER for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultStr2Tn<T>::validErrorHandlers().size() ; ++i) std::cout << DefaultStr2Tn<T>::validErrorHandlers()[i] << ", ";
  std::cout << std::endl;
  conversionFP_S2T_iC<T, 0,
      FROMCHARS_VARIANTIDX, S2N_VARIANTIDX, STRINGSTREAM_VARIANTIDX >(vStr, valInf, filePath, lineNo);
}


inline void popLastChar(std::string& str, const char FPtype)
{
  if (!str.empty() && str.back() == FPtype) str.pop_back();
}

inline void removeDoublePrefix(std::string& str)
{
  static const std::string prefix = "double(";
  static const std::string _prefix = "-double(";
  static const std::string suffix = "L)";

  // Ensure the string actually starts with prefix and ends with suffix
  if (str.size() >= prefix.size() + suffix.size() &&
      str.compare(0, prefix.size(), prefix) == 0 &&
      str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0) {
        
      str = str.substr(prefix.size(), str.size() - prefix.size() - suffix.size());
  } else
  if (str.size() >= (_prefix.size() + suffix.size()) &&
      str.compare(0, _prefix.size(), _prefix) == 0 &&
      str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0)
  {
      str = str.substr(_prefix.size(), str.size() - _prefix.size() - suffix.size());
      str = std::string{"-"} + str;
  }
}

template <c_floating_point T, size_t SUPPORTED_FUNCTION_FLOATTYPE>
void test_S2T_floatingPointBoundry(std::string str, const T expVal,
                                   const std::string& filePath, int lineNo )
{
  if constexpr (std::is_same_v<T, float>)
  {
    popLastChar(str, 'F');
  } else if constexpr (std::is_same_v<T, double>)
  {
    removeDoublePrefix(str);
  } else if constexpr (std::is_same_v<T, long double>)
  {
    popLastChar(str, 'L');
  }

  constexpr size_t    FROMCHARS_VARIANTIDX = (SUPPORTED_FUNCTION_FLOATTYPE & 1) ? 0 : 2;
  constexpr size_t          S2N_VARIANTIDX = (SUPPORTED_FUNCTION_FLOATTYPE & 2) ? 0 : 2;
  constexpr size_t STRINGSTREAM_VARIANTIDX = (SUPPORTED_FUNCTION_FLOATTYPE & 4) ? 0 : 2;

  std::cout << "\nSUPPORTED_FUNCTION_FLOATTYPE=" << SUPPORTED_FUNCTION_FLOATTYPE << " : FROMCHARS_VARIANTIDX=" << FROMCHARS_VARIANTIDX
            << " : S2N_VARIANTIDX=" << S2N_VARIANTIDX << " : STRINGSTREAM_VARIANTIDX=" << STRINGSTREAM_VARIANTIDX << std::endl;

  conversionFP_BoundaryCheck_S2T< T,
                                  FROMCHARS_VARIANTIDX, S2N_VARIANTIDX, STRINGSTREAM_VARIANTIDX >
                                (str, expVal, filePath, lineNo);
};


template <c_floating_point T>
std::string floatingPointToRoundTripString(const T value)
{
    std::ostringstream oss;
    oss << std::setprecision(precision_T2Str<T>())
        << value;

    return oss.str();
}


template <c_floating_point T, size_t SUPPORTED_FUNCTION_FLOATTYPE>
void test_S2T_epsilonFloatingPointBoundry(
    const std::string& filePath, int lineNo)
{
  const T halfEpsilon =
      std::numeric_limits<T>::epsilon() / T(2);

  test_S2T_floatingPointBoundry<T, SUPPORTED_FUNCTION_FLOATTYPE>(
      floatingPointToRoundTripString(halfEpsilon),
      halfEpsilon, filePath, lineNo);


  const T negativeHalfEpsilon = -halfEpsilon;

  test_S2T_floatingPointBoundry<T, SUPPORTED_FUNCTION_FLOATTYPE>(
      floatingPointToRoundTripString(negativeHalfEpsilon),
      negativeHalfEpsilon, filePath, lineNo);
}

//	Largest positive subnormal
template <c_floating_point T, size_t SUPPORTED_FUNCTION_FLOATTYPE>
void test_S2T_LargestPositiveSubnormalFloatingPointBoundry(
    const std::string& filePath, int lineNo)
{
  if constexpr (std::numeric_limits<T>::has_denorm != std::denorm_absent)
  {
    const T largestSubnormal = std::nextafter(
        std::numeric_limits<T>::min(), T(0));

    test_S2T_floatingPointBoundry<T, SUPPORTED_FUNCTION_FLOATTYPE>(
        floatingPointToRoundTripString(largestSubnormal),
        largestSubnormal, filePath, lineNo);


    const T negativeLargestSubnormal = std::nextafter(
        -std::numeric_limits<T>::min(), T(0));

    test_S2T_floatingPointBoundry<T, SUPPORTED_FUNCTION_FLOATTYPE>(
        floatingPointToRoundTripString(negativeLargestSubnormal),
        negativeLargestSubnormal, filePath, lineNo);
  }
}





template <c_floating_point T, size_t IDX_CONV_PROCESS, typename V>
      requires ( std::is_same_v<V, T> || std::is_same_v<V, variantReturnType<T>> )
void conversionFP_T2S_iC(const V& val, const std::string& expStr,
                         const std::string& filePath, int lineNo,
                         size_t precision = converter::precision_T2Str<T>())
{
  constexpr Tn2StrConversionProcess CONV_PROCESS =
        DefaultTn2Str<T>::validConversionProcesses()[IDX_CONV_PROCESS];
  std::string valConStr = ConvertFromVal<V , CONV_PROCESS>::ToStr(val);

  std::cout
      << "T2S diagnostic:"
      << " type=" << specializedTypes::get_name<T>()
      << " process=" << CONV_PROCESS
      << " value=" << std::hexfloat << val
      << std::defaultfloat
      << " valConStr='" << valConStr << "'"
      << " expectedStr='"  << expStr << "'"
      << '\n';

  //unittest::ExpectEqual2(std::string, valConStr, expStr);
  unittest::ExpectT2SEqivalance2(T, valConStr, expStr, precision);
  

  if constexpr ( (IDX_CONV_PROCESS+1) < DefaultTn2Str<T>::validConversionProcesses().size() )
  {
    conversionFP_T2S_iC  <T, (IDX_CONV_PROCESS+1), V >(val, expStr, filePath, lineNo, precision);
  }
}


template <c_floating_point T, typename V = T>
      requires ( std::is_same_v<V, T> || std::is_same_v<V, variantReturnType<T>> )
void conversionFP_BoundaryCheck_T2S(const V& val, const std::string& expStr,
                                    const std::string& filePath, int lineNo,
                                    size_t precision = converter::precision_T2Str<T>() )
{
  std::cout << "T2S : CONV_PROCESS for type [" << specializedTypes::get_name<T>() << "] : ";
  for(size_t i = 0; i < DefaultTn2Str<T>::validConversionProcesses().size() ; ++i) std::cout << DefaultTn2Str<T>::validConversionProcesses()[i] << ", ";
  std::cout << std::endl;
  conversionFP_T2S_iC<T, 0, V >(val, expStr, filePath, lineNo, precision);
}

template <c_floating_point T >
void test_T2S_floatingPointBoundry(const T val, std::string expStr,
                                   const std::string& filePath, int lineNo,
                                   size_t precision = converter::precision_T2Str<T>() )
{
  if constexpr (std::is_same_v<T, float>)
  {
    popLastChar(expStr, 'F');
  } else if constexpr (std::is_same_v<T, double>)
  {
    removeDoublePrefix(expStr);
  } else if constexpr (std::is_same_v<T, long double>)
  {
    popLastChar(expStr, 'L');
  }

  conversionFP_BoundaryCheck_T2S< T >
                                (val, expStr, filePath, lineNo, precision);
};


template <c_floating_point T>
void test_T2S_epsilonFloatingPointBoundry(
    const std::string& filePath, int lineNo)
{
  const T halfEpsilon =
      std::numeric_limits<T>::epsilon() / T(2);

  test_T2S_floatingPointBoundry<T>(
      halfEpsilon,
      floatingPointToRoundTripString(halfEpsilon),
      filePath, lineNo);


  const T negativeHalfEpsilon = -halfEpsilon;

  test_T2S_floatingPointBoundry<T>(
      negativeHalfEpsilon,
      floatingPointToRoundTripString(negativeHalfEpsilon),
      filePath, lineNo);


  const T onePlusHalfEpsilon =
      T{1} + std::numeric_limits<T>::epsilon() / T(2);

  test_T2S_floatingPointBoundry<T>(
      onePlusHalfEpsilon,
      floatingPointToRoundTripString(onePlusHalfEpsilon),
      filePath, lineNo);

}



template <c_floating_point T>
void test_T2S_LargestPositiveSubnormalFloatingPointBoundry(
    const std::string& filePath, int lineNo)
{
  if constexpr (std::numeric_limits<T>::has_denorm != std::denorm_absent)
  {
    const T largestSubnormal = std::nextafter(
        std::numeric_limits<T>::min(), T(0));

    test_T2S_floatingPointBoundry<T>(
        largestSubnormal,
        floatingPointToRoundTripString(largestSubnormal),
        filePath, lineNo);


    const T negativeLargestSubnormal = std::nextafter(
        -std::numeric_limits<T>::min(), T(0));

    test_T2S_floatingPointBoundry<T>(
        negativeLargestSubnormal,
        floatingPointToRoundTripString(negativeLargestSubnormal),
        filePath, lineNo);
  }
}


int main()
{
#if defined(_MSC_VER)
  commonUtils::disable_msvc_popups();  // failed assert() generates popus in msvc
#endif

  int rv = 0;
  try {

    std::cout << "testFloatingPointBoundary : S2T : +ve and -ve zero's" << std::endl;
    conversionFP_BoundaryCheck_S2T<float>      ("0.0",  0.0F, __FILE__, __LINE__);
    conversionFP_BoundaryCheck_S2T<double>     ("0.0",  0.0 , __FILE__, __LINE__);
    conversionFP_BoundaryCheck_S2T<long double>("0.0",  0.0L, __FILE__, __LINE__);

    conversionFP_BoundaryCheck_S2T<float>      ("-0.0",  -0.0F, __FILE__, __LINE__);
    conversionFP_BoundaryCheck_S2T<double>     ("-0.0",  -0.0 , __FILE__, __LINE__);
    conversionFP_BoundaryCheck_S2T<long double>("-0.0",  -0.0L, __FILE__, __LINE__);

    std::cout << std::endl << "testFloatingPointBoundary :: S2T :: std::numeric_limits<T>::min()" << std::endl;
    test_S2T_floatingPointBoundry<float,       TEST_SUPPORTED_MIN_FLT_ALL_S2T> (STRINGIFY(FLT_MIN),  std::numeric_limits<float>::min(),        __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<double,      TEST_SUPPORTED_MIN_DBL_ALL_S2T> (STRINGIFY(DBL_MIN),  std::numeric_limits<double>::min(),       __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<long double, TEST_SUPPORTED_MIN_LDBL_ALL_S2T>(STRINGIFY(LDBL_MIN), std::numeric_limits<long double>::min(),  __FILE__, __LINE__ );

    std::cout << std::endl << "testFloatingPointBoundary :: S2T :: std::numeric_limits<T>::max()" << std::endl;
    test_S2T_floatingPointBoundry<float,       TEST_SUPPORTED_MAX_FLT_ALL_S2T> (STRINGIFY(FLT_MAX),  std::numeric_limits<float>::max(),        __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<double,      TEST_SUPPORTED_MAX_DBL_ALL_S2T> (STRINGIFY(DBL_MAX),  std::numeric_limits<double>::max(),       __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<long double, TEST_SUPPORTED_MAX_LDBL_ALL_S2T>(STRINGIFY(LDBL_MAX), std::numeric_limits<long double>::max(),  __FILE__, __LINE__ );

    std::cout << std::endl << "testFloatingPointBoundary :: S2T :: std::numeric_limits<T>::denorm_min()" << std::endl;
    test_S2T_floatingPointBoundry<float,       TEST_SUPPORTED_DENORM_MIN_FLT_ALL_S2T> (STRINGIFY(FLT_TRUE_MIN),  std::numeric_limits<float>::denorm_min(),        __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<double,      TEST_SUPPORTED_DENORM_MIN_DBL_ALL_S2T> (STRINGIFY(DBL_TRUE_MIN),  std::numeric_limits<double>::denorm_min(),       __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<long double, TEST_SUPPORTED_DENORM_MIN_LDBL_ALL_S2T>(STRINGIFY(LDBL_TRUE_MIN), std::numeric_limits<long double>::denorm_min(),  __FILE__, __LINE__ );

    std::cout << std::endl << "testFloatingPointBoundary :: S2T :: std::numeric_limits<T>::epsilon()" << std::endl;
    test_S2T_floatingPointBoundry<float,       TEST_SUPPORTED_EPS_FLT_ALL_S2T> (STRINGIFY(FLT_EPSILON),  std::numeric_limits<float>::epsilon(),        __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<double,      TEST_SUPPORTED_EPS_DBL_ALL_S2T> (STRINGIFY(DBL_EPSILON),  std::numeric_limits<double>::epsilon(),       __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<long double, TEST_SUPPORTED_EPS_LDBL_ALL_S2T>(STRINGIFY(LDBL_EPSILON), std::numeric_limits<long double>::epsilon(),  __FILE__, __LINE__ );


    //      std::numeric_limits<float>::lowest() == -FLT_MAX,
    std::cout << std::endl << "testFloatingPointBoundary :: S2T :: std::numeric_limits<T>::lowest()" << std::endl;
    test_S2T_floatingPointBoundry<float,       TEST_SUPPORTED_LOW_FLT_ALL_S2T> (STRINGIFY2(FLT_MAX),  std::numeric_limits<float>::lowest(),        __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<double,      TEST_SUPPORTED_LOW_DBL_ALL_S2T> (STRINGIFY2(DBL_MAX),  std::numeric_limits<double>::lowest(),       __FILE__, __LINE__ );
    test_S2T_floatingPointBoundry<long double, TEST_SUPPORTED_LOW_LDBL_ALL_S2T>(STRINGIFY2(LDBL_MAX), std::numeric_limits<long double>::lowest(),  __FILE__, __LINE__ );


    //      std::numeric_limits<T>::epsilon() / T(2)
    std::cout << std::endl
              << "testFloatingPointBoundary :: S2T :: epsilon() / 2"
              << std::endl;

    test_S2T_epsilonFloatingPointBoundry<float,
        TEST_SUPPORTED_EPS_FLT_ALL_S2T>(__FILE__, __LINE__);

    test_S2T_epsilonFloatingPointBoundry<double,
        TEST_SUPPORTED_EPS_DBL_ALL_S2T>(__FILE__, __LINE__);

    test_S2T_epsilonFloatingPointBoundry<long double,
        TEST_SUPPORTED_EPS_LDBL_ALL_S2T>(__FILE__, __LINE__);


    //      std::nextafter(
    //          std::numeric_limits<T>::min(), T(0)),
    // nextafter(min(), 0)	Largest positive subnormal
    std::cout << std::endl
              << "testFloatingPointBoundary :: S2T :: std::nextafter(std::numeric_limits<T>::min(), T(0))"
              << std::endl;

    test_S2T_LargestPositiveSubnormalFloatingPointBoundry<float,
        TEST_SUPPORTED_DENORM_MIN_FLT_ALL_S2T>(__FILE__, __LINE__);

    test_S2T_LargestPositiveSubnormalFloatingPointBoundry<double,
        TEST_SUPPORTED_DENORM_MIN_DBL_ALL_S2T>(__FILE__, __LINE__);

    test_S2T_LargestPositiveSubnormalFloatingPointBoundry<long double,
        TEST_SUPPORTED_DENORM_MIN_LDBL_ALL_S2T>(__FILE__, __LINE__);



    std::cout << "testFloatingPointBoundary : T2S : +ve and -ve zero's" << std::endl;
    conversionFP_BoundaryCheck_T2S<float>      (0.0F, "0",  __FILE__, __LINE__);
    conversionFP_BoundaryCheck_T2S<double>     (0.0 , "0",  __FILE__, __LINE__);
    conversionFP_BoundaryCheck_T2S<long double>(0.0L, "0",  __FILE__, __LINE__);

    conversionFP_BoundaryCheck_T2S<float>      (-0.0F, "-0",  __FILE__, __LINE__);
    conversionFP_BoundaryCheck_T2S<double>     (-0.0 , "-0",  __FILE__, __LINE__);
    conversionFP_BoundaryCheck_T2S<long double>(-0.0L, "-0",  __FILE__, __LINE__);

    std::cout << std::endl << "testFloatingPointBoundary :: T2S :: std::numeric_limits<T>::min()" << std::endl;
    test_T2S_floatingPointBoundry<float      > (std::numeric_limits<float>::min(),       STRINGIFY(FLT_MIN),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::min(),      STRINGIFY(DBL_MIN),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::min(), STRINGIFY(LDBL_MIN),  __FILE__, __LINE__ );

    std::cout << std::endl << "testFloatingPointBoundary :: T2S :: std::numeric_limits<T>::max()" << std::endl;
    test_T2S_floatingPointBoundry<float      > (std::numeric_limits<float>::max(),       STRINGIFY(FLT_MAX),   __FILE__, __LINE__ );
#if defined(_MSC_VER)       && \
    !defined(__clang__)     && \
    !defined(__INTEL_COMPILER) && \
    !defined(__INTEL_LLVM_COMPILER)
    // Microsoft cl.exe
    //    std::numeric_limits<double>::max() = '1.7976931348623157e+308'
    //                    STRINGIFY(DBL_MAX) = '1.7976931348623158e+308'
    //    precision = '17'
    //  This compares two different things:
    //  - The actual value is a native binary floating-point value.
    //  - The expected string is generated from a decimal macro representation.
    //  Those are not guaranteed to produce identical strings.
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::max(),      "1.7976931348623157e+308",   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::max(), "1.7976931348623157e+308",   __FILE__, __LINE__ );
#else
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::max(),      STRINGIFY(DBL_MAX),          __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::max(), STRINGIFY(LDBL_MAX),  __FILE__, __LINE__ );
#endif

    std::cout << std::endl << "testFloatingPointBoundary :: T2S :: std::numeric_limits<T>::denorm_min()" << std::endl;
    test_T2S_floatingPointBoundry<float      > (std::numeric_limits<float>::denorm_min(),       STRINGIFY(FLT_TRUE_MIN),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::denorm_min(),      STRINGIFY(DBL_TRUE_MIN),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::denorm_min(), STRINGIFY(LDBL_TRUE_MIN),  __FILE__, __LINE__ );

    std::cout << std::endl << "testFloatingPointBoundary :: T2S :: std::numeric_limits<T>::epsilon()" << std::endl;
    test_T2S_floatingPointBoundry<float      > (std::numeric_limits<float>::epsilon(),       STRINGIFY(FLT_EPSILON),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::epsilon(),      STRINGIFY(DBL_EPSILON),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::epsilon(), STRINGIFY(LDBL_EPSILON),  __FILE__, __LINE__ );

    //      std::numeric_limits<float>::lowest() == -FLT_MAX,
    std::cout << std::endl << "testFloatingPointBoundary :: T2S :: std::numeric_limits<T>::lowest()" << std::endl;
    test_T2S_floatingPointBoundry<float      > (std::numeric_limits<float>::lowest(),       STRINGIFY2(FLT_MAX),   __FILE__, __LINE__ );
#if defined(_MSC_VER)       && \
    !defined(__clang__)     && \
    !defined(__INTEL_COMPILER) && \
    !defined(__INTEL_LLVM_COMPILER)
    // Microsoft cl.exe
    // refer comments in std::numeric_limits<T>::max()
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::lowest(),      "-1.7976931348623157e+308",   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::lowest(), "-1.7976931348623157e+308",   __FILE__, __LINE__ );
#else
    test_T2S_floatingPointBoundry<double     > (std::numeric_limits<double>::lowest(),      STRINGIFY2(DBL_MAX),   __FILE__, __LINE__ );
    test_T2S_floatingPointBoundry<long double> (std::numeric_limits<long double>::lowest(), STRINGIFY2(LDBL_MAX),  __FILE__, __LINE__ );
#endif


    //      std::numeric_limits<T>::epsilon() / T(2)
    //     -std::numeric_limits<T>::epsilon() / T(2)
    std::cout << std::endl
              << "testFloatingPointBoundary :: T2S :: { epsilon() / 2 } : { -epsilon() / 2 }"
              << std::endl;

    test_T2S_epsilonFloatingPointBoundry<float>(__FILE__, __LINE__);

    test_T2S_epsilonFloatingPointBoundry<double>(__FILE__, __LINE__);

    test_T2S_epsilonFloatingPointBoundry<long double>(__FILE__, __LINE__);


    //      std::nextafter( std::numeric_limits<T>::min(), T(0))     Largest positive subnormal
    //      std::nextafter(-std::numeric_limits<T>::min(), T(0))
    std::cout << std::endl
              << "testFloatingPointBoundary :: T2S :: {  std::nextafter(std::numeric_limits<T>::min(), T(0)) } : { -std::nextafter(std::numeric_limits<T>::min(), T(0)) }"
              << std::endl;

    test_T2S_LargestPositiveSubnormalFloatingPointBoundry<float>(__FILE__, __LINE__);

    test_T2S_LargestPositiveSubnormalFloatingPointBoundry<double>(__FILE__, __LINE__);

    test_T2S_LargestPositiveSubnormalFloatingPointBoundry<long double>(__FILE__, __LINE__);


  } catch (const std::exception& ex) {
    std::cout << "Test Failed : err-msg : " << ex.what() << std::endl;
    rv = 1;
  }

  return rv;
}
