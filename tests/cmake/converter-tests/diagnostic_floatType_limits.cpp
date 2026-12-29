#include <charconv>
#include <cfloat>
#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>

#include <concepts>
#include <iostream>
#include <type_traits>

#include <converter/_workaroundConfig.h>


char* os = nullptr;
char* compiler = nullptr;

#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)

template <std::floating_point T >
void diagnostic_S2T_floatingPointLimits(const std::string& fpType)
{
  constexpr size_t flag_FP =
        (std::is_same_v<T, float>) ? 1 : 
           (
             (std::is_same_v<T, double>) ? 2 :
                (
                  (std::is_same_v<T, long double>) ? 4 : 0
                )
           );


            // "#OS,compiler,float-type,"
  std::cout << os << "," << compiler << "," << flag_FP << ": " << fpType << ","
            // "sizeof(T),std::numeric_limits<T>::digits,std::numeric_limits<T>::digits10,"
            << sizeof(T) << "," << std::numeric_limits<T>::digits << "," << std::numeric_limits<T>::digits10 << ","
            // "std::numeric_limits<T>::max_digits10\n"
            << std::numeric_limits<T>::max_digits10 << ","
            // The LDBL_MANT_DIG macro provides an independent cross-check against numeric_limits<long double>::digits
            << LDBL_MANT_DIG << ","
            << LDBL_MAX_EXP  << "\n";

};




int main(int argc, char* argv[])
{
  if (argc != 3)
  {
      std::cerr << "Usage: " << argv[0] << " <OS> <compiler>" << std::endl;
      return 1;
  }

  os = argv[1];
  compiler = argv[2];


/*
    std::cout
        << "#OS,compiler,float-type,"
        << "sizeof(T),std::numeric_limits<T>::digits,std::numeric_limits<T>::digits10,"
        << "std::numeric_limits<T>::max_digits10,LDBL_MANT_DIG,LDBL_MAX_EXP\n";
*/

  diagnostic_S2T_floatingPointLimits<float>(STRINGIFY(float));
  diagnostic_S2T_floatingPointLimits<double>(STRINGIFY(double));
  diagnostic_S2T_floatingPointLimits<long double>(STRINGIFY(long double));

  return 0;
}
