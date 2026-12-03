#ifndef _OXC_MISCFUN_H
#define _OXC_MISCFUN_H

#include <cstdint>
#include <cctype>
#include <limits>
#include <algorithm>
#include <numeric>

#include <oxc_base.h>


/** return position of first setted bit LSB=0, or FF if 0 */
constexpr uint8_t numFirstBit( uint32_t a );

extern const char hex_digits[];
extern const char dec_digits[];

// 64/log_2[10] \approx 20
inline const std::size_t INT_STR_SZ_DEC { 24 };
inline const std::size_t INT_STR_SZ_HEX { 20 };

// converts char to hex represenration (2 digits+EOL, store to s)
char* char2hex( char c, char *s );
// converts uint32 to hex represenration (8(64=16) digits+EOL, store to s)
char* word2hex(  uint32_t d, char *s );
char* u64_2hex(  uint64_t d, char *s );
char* short2hex( uint16_t d, char *s );
// returns pointer to added '\0' at the end
char* i2dec_n( int v,      char *s, unsigned min_sz = 1, char fill_ch = ' ' );
char* u2dec_n( unsigned v, char *s, unsigned min_sz = 1, char fill_ch = ' ' );
// if s == 0 returns ptr to inner static buffer
char* i2dec( int v, char *s, unsigned min_sz = 1, char fill_ch = ' ' );
// fixed point int representation to string
char* ifcvt( int v, int mult, char *s, unsigned min_sz_frac = 1,  unsigned min_sz_int = 1, char plus_ch = ' ' );

struct BitNames {
  uint8_t s; //* start bit number (from 0);
  uint8_t n; //* number of bits (0 - struct array end)
  const char *const name; //* bit name or bitfield base (nullptr-end too)
};

//* just holds pointer to buffer and its size
struct CStr {
  constexpr CStr( char *a_s, std::size_t a_n ) : s( a_s ), n( a_n ) {};
  template<std::size_t N> explicit constexpr CStr( char (&a_s)[N] ) : s( a_s ), n(N) {};
  char *s;
  const std::size_t n;
};


inline constexpr int sign( int x ) { return (x>0) ? 1 : ( (x<0) ? -1: 0 ) ; }

inline constexpr int imin( int a, int b ) { return (a<b) ? a : b; }
inline constexpr int imax( int a, int b ) { return (a>b) ? a : b; }

inline constexpr uint32_t powers_of_10_i[] {
           1,
          10,
         100,
        1000,
       10000,
      100000,
     1000000,
    10000000,
   100000000,
  1000000000, // max for 32bit
  0xFFFFFFFF, // guard
};

//* returns 10^p, p >= 0
inline constexpr uint32_t exp10i( uint32_t p )
{
  return powers_of_10_i[p];
}

// TODO: callback for parameter parsing: default $a .. $z
__weak int* int_val_ptr( const char *s  );

template<typename T>
std::optional<T> strtoT( const char *s );

template<>
std::optional<long> strtoT( const char *s );

template<>
std::optional<int> strtoT( const char *s );

template<>
std::optional<unsigned long> strtoT( const char *s );

template<>
std::optional<float> strtoT( const char *s );

template<>
std::optional<double> strtoT( const char *s );


template<typename T>
bool specstr2v( const char *s, T &v, T vmin = std::numeric_limits<T>::lowest(), T vmax  = std::numeric_limits<T>::max() )
{
  if( s[0] == '=' &&  s[1] == '<' && s[2] == '\0' ) {
    v = vmin;
    return true;
  }
  if( s[0] == '=' &&  s[1] == '>' && s[2] == '\0' ) {
    v = vmax;
    return true;
  }

  if( s[0] == '%' && isdigit(s[1]) ) {
    const int percent = std::clamp( atoi(s+1), 0, 100 );
    v = vmin + ( vmax - vmin ) * percent / 100;
    return true;
  }
  return false;
}

template<typename T>
bool arg2T( int narg, int argc, const char * const * argv, T *v, T vmin, T vmax )
{
  if( narg >= argc || !argv || !v || narg >= argc ) {
    return false;
  }

  const char *s = argv[narg];
  if( specstr2v( s, *v, vmin, vmax ) ) {
    return true;
  }

  T l { vmin };
  if( int *vx = int_val_ptr( s ) ) {
    l = static_cast<T>(*vx);
  } else {
    auto l0 = strtoT<T>( argv[narg] );
    // any non-digital string (like 'def') will get it
    if( !l0 ) {
      return false;
    }
    l = l0.value_or( vmin );
  }
  *v = std::clamp( l, vmin, vmax );
  return true;
}

template<typename T>
T arg2T_d( int narg, int argc, const char * const * argv, T def,
    T vmin = std::numeric_limits<T>::lowest(), T vmax  = std::numeric_limits<T>::max() )
{
  T v { def };
  arg2T( narg, argc, argv, &v, vmin, vmax );
  return v;
}

// converts given arg to int, with check and limits, =< => %proc
//  with default value
// #define arg2long_d arg2T_d
// #define arg2ulong_d arg2T_d
// sepatate functions gives us shoter code.
long arg2long_d( int narg, int argc, const char * const * argv, long def,
                 long vmin = std::numeric_limits<long>::lowest(), long vmax = std::numeric_limits<long>::max() );
unsigned long arg2ulong_d( int narg, int argc, const char * const * argv, unsigned long def,
                 unsigned long vmin= std::numeric_limits<unsigned long>::lowest(), unsigned long vmax = std::numeric_limits<unsigned long>::max() );
inline bool arg2bool_d( int narg, int argc, const char * const * argv, bool def = false )
  { return (bool)(arg2long_d(narg,argc,argv,def,false,true)); };


 // swap bytes in 16-bits
inline uint16_t rev16( uint16_t v ) { return (uint16_t)__REV16( v );}
void rev16( uint16_t *v, std::size_t n );
 // swap bytes in 32-bits
inline uint32_t rev32( uint32_t v ) { return (uint32_t)__REV( v );}

inline uint8_t uint8_to_bcd( uint8_t v ) {
  return ( v % 10 ) + (( v / 10 ) << 4);
}

inline uint8_t bcd_to_uint8( uint8_t bcd ) {
  return ( bcd & 0x0F ) + 10 * ( bcd >> 4 );
}

void bcd_to_char2( uint8_t bcd, char *s );

// converts decimal to 3-byte string w/o null termnation
void u2_3dig( unsigned n, char *s );

//* increments s pointer: skip spaces
inline void skip_ws( const char *& s ) { for( ; *s == ' ' ; ++s ) { /* NOP */ } }

inline const unsigned maxSimpleNameLength = 32; // simple name, with [] and dots
inline const unsigned maxExprNameLength   = 64; // with spaces, [nnn], dots

bool isNameChar1( char c ); // first char in name only
bool isNameChar( char c );  // and digits too

//* try to split string in form "  name0.name1[ idx ] "
//  spaces ignored, index optional (-1)
//  special index values: -1 = no, -2 = '*', -3 = '@'
//  eptr points to first unconverted char
//  d0 must be maxSimpleNameLength length at least
//  d1 must be maxExprNameLength length at least
bool splitNameWithIdx( const char *s, char *d0, char *d1, int &idx, const char **eptr = nullptr );

namespace oxc {

struct RunLoopData {
  RunLoopData( uint32_t t_step_,  uint32_t t_all_ ) noexcept
    : t_step( t_step_ > 0 ? t_step_ : 1 ), t_all( t_all_ ) {};
  RunLoopData( uint32_t t_step_,  Amount n ) noexcept
    : t_step( t_step_ > 0 ? t_step_ : 1 ), t_all( n.value() * t_step ) {};
  uint32_t t_step; //* ms
  uint32_t t_all;
};

struct RunLoopState {
  uint32_t i     {    0 }; //* iteration
  uint32_t tc    {    0 }; //* calculated time ( i*t_step )
  uint32_t tcm   {    0 }; //* measured time from very start
};

struct RunStageData {
  explicit constexpr RunStageData( std::span<const uint32_t> durations_ ) noexcept
    : single( {0} ), durations( durations_ ) {};
  explicit constexpr RunStageData( uint32_t single_ ) noexcept
    : single( {single_} ), durations( single ) {};
  constexpr uint32_t t_all() const { return std::accumulate( durations.begin(), durations.end(), 0_u32 ); }
  uint32_t single[1];
  std::span<const uint32_t> durations;
};

struct RunStageState {
  void init( const RunStageData *rsd_ ) noexcept {
    if( !rsd_ ) { return; }
    rsd = rsd_; stage = 0xFFFFFFFF; // for overflow on first call
    tr = trm = start_stage = end_stage = 0; changed = true;
  }
  ReturnCode step( const RunLoopState &rls ) noexcept;
  const RunStageData *rsd { nullptr };
  uint32_t stage       { 0 };  //* stage index
  uint32_t tr          { 0 };  //* calculated time relative to stage start
  uint32_t trm         { 0 };  //* relative measured time
  uint32_t start_stage { 0 };  //* current stage start time in ms
  uint32_t end_stage   { 0 };  //* current stage end   time in ms
  bool changed      { true };  //* stage change flag
};


using run_periodic_fun = ReturnCode (*)( const RunLoopState &rls, const RunLoopData &rld, void *data );

ReturnCode run_periodic( const RunLoopData &rld, run_periodic_fun fun, void *data );

};

#endif

