#include <cstdlib>
#include <cstring>
#include <algorithm>

#include <oxc_miscfun.h>
// for user_vars
#include <oxc_debug1.h>

using namespace oxc;

constexpr uint8_t numFirstBit( uint32_t a )
{
  for( uint8_t n = 0; n<sizeof(a)*8; ++n ) {
    if( a & 1 ) {
      return n;
    }
    a >>= 1;
  }
  return 0xFF;
}

const char hex_digits[] = "0123456789ABCDEFG";
const char dec_digits[] = "0123456789???";


char* char2hex( char c, char *s )
{
  if( !s ) {
    return nullptr;
  }
  s[0] = hex_digits[ (uint8_t)(c) >> 4 ];
  s[1] = hex_digits[ c & 0x0F ];
  s[2] = '\0';
  return s;
}

char* word2hex( uint32_t d,  char *s )
{
  if( !s ) {
    return nullptr;
  }
  for( int i=7; i>=0; --i ) {
    s[i] = hex_digits[ d & 0x0F ];
    d >>= 4;
  }
  s[8] = '\0';
  return s;
}

char* u64_2hex( uint64_t d,  char *s )
{
  if( !s ) {
    return nullptr;
  }
  for( int i=15; i>=0; --i ) {
    s[i] = hex_digits[ d & 0x0F ];
    d >>= 4;
  }
  s[16] = '\0';
  return s;
}

char* short2hex( uint16_t d,  char *s )
{
  if( !s ) {
    return nullptr;
  }

  for( int i=3; i>=0; --i ) {
    s[i] = hex_digits[ d & 0x0F ];
    d >>= 4;
  }
  s[4] = '\0';
  return s;
}

char* u2dec_n( unsigned v, char *s, unsigned min_sz, char fill_ch )
{
  if( !s ) {
    return nullptr;
  }
  min_sz = std::clamp( min_sz, 1u, INT_STR_SZ_DEC-2 );

  unsigned nc { 0 };

  char tbuf[INT_STR_SZ_DEC];
  char *tmpptr { tbuf };
  *tmpptr++ = '\0'; // will be EOS after reversal

  do {
    *tmpptr++ = dec_digits[ v % 10 ]; ++nc;
  } while( v /= 10 );

  while( nc < min_sz ) {
    *tmpptr++ = fill_ch; ++nc;
  }

  char *bufptr = s;
  while( ( *bufptr++ = *--tmpptr ) != '\0' ) {
    /* NOP */
  }
  --bufptr; // compensate overrun, so in mut pint now to '\0'
  return bufptr;
}



char* i2dec_n( int v, char *s, unsigned min_sz, char fill_ch )
{
  if( !s ) {
    return nullptr;
  }
  min_sz = std::clamp( min_sz, 1u, INT_STR_SZ_DEC-2 );

  unsigned u, nc { 0 };

  bool neg { false };
  if( v < 0 ){ //  sign
    u = ( (unsigned)(-(1+v)) ) + 1; // INT_MIN handling
    neg = true;
  } else {
    u=v;
  }

  char tbuf[INT_STR_SZ_DEC];
  char *tmpptr { tbuf };
  *tmpptr++ = '\0'; // will be EOS after reversal

  do {
    *tmpptr++ = dec_digits[ u % 10 ]; ++nc;
  } while( u /= 10 );

  if( neg ) {
    *tmpptr++ = '-'; ++nc;
  }

  while( nc < min_sz ) {
    *tmpptr++ = fill_ch; ++nc;
  }

  char *bufptr = s;
  while( ( *bufptr++ = *--tmpptr ) != '\0' ) {
    /* NOP */
  }

  return bufptr;
}

char* i2dec( int v, char *s, unsigned min_sz, char fill_ch )
{
  static char sbuf[INT_STR_SZ_DEC];
  if( !s ) {
    s = sbuf;
  }
  i2dec_n( v, s, min_sz, fill_ch );
  return s;
}


char* ifcvt( int v, int mult, char *s, unsigned min_sz_frac,  unsigned min_sz_int, char plus_ch  )
{
  if( !s ) {
    return nullptr;
  }
  int i1 = v / mult;
  int i2 = v - i1 * mult;
  char sig = '-';
  if( i1 >=0  &&  i2 >= 0 ) {
    sig = plus_ch;
  }
  if( i1 < 0 ) { i1 = -i1; }
  if( i2 < 0 ) { i2 = -i2; }
  s[0] = sig; s[1] = '\0';
  char int_fill = ' ';
  if( min_sz_int > 1 ) { int_fill = '0'; };

  char t[INT_STR_SZ_DEC];
  i2dec( i1, t, min_sz_int,  int_fill ); strncat( s, t, INT_STR_SZ_DEC ); strncat( s, ".", INT_STR_SZ_DEC );
  i2dec( i2, t, min_sz_frac, '0'     );  strncat( s, t, INT_STR_SZ_DEC );
  return s;
}

__weak int* int_val_ptr( const char *s  )
{
  if( !s || s[0] != '$' || s[2] != '\0' || s[1] < 'a' || s[1] > 'z' ) {
    return nullptr;
  }
  return &( user_vars[ s[1] - 'a'] );
}

template<>
std::optional<long> strtoT( const char *s )
{
  char *eptr;
  long  v = strtol( s, &eptr, 0 );
  if( *eptr != '\0' ) {
    return {};
  }
  return v;
}

template<>
std::optional<int> strtoT( const char *s )
{
  static_assert( sizeof(int) == sizeof(long) );
  return strtoT<long>( s );
}

template<>
std::optional<unsigned long> strtoT( const char *s )
{
  char *eptr;
  unsigned long  v = strtoul( s, &eptr, 0 );
  if( *eptr != '\0' ) {
    return {};
  }
  return v;
}



long arg2long_d( int narg, int argc, const char * const * argv, long def,
                 long vmin, long vmax )
{
  return arg2T_d( narg, argc, argv, def, vmin, vmax );
}


unsigned long arg2ulong_d( int narg, int argc, const char * const * argv, unsigned long def,
                  unsigned long vmin, unsigned long vmax )
{
  return arg2T_d( narg, argc, argv, def, vmin, vmax );
}


void rev16( uint16_t *v, std::size_t n )
{
  if( !v ) { return; }
  for( std::size_t i=0; i<n; ++i ) {
    uint16_t t = v[i];
    t = __REV16( t );
    v[i] = t;
  }
}

void bcd_to_char2( uint8_t bcd, char *s )
{
  if( !s ) { return; };
  s[1] = '0' + ( bcd & 0x0F );
  s[0] = '0' + ( bcd >> 4 );
}

void u2_3dig( unsigned n, char *s )
{
  if( !s ) { return; }
  s[2] = '0' + n % 10; n /= 10;
  s[1] = '0' + n % 10; n /= 10;
  s[0] = '0' + n % 10;
}

bool isNameChar1( char c )
{
  if( c >= 'A' && c <= 'Z' ) {
    return true;
  }
  if( c >= 'a' && c <= 'z' ) {
    return true;
  }
  if( c == '_' ) {
    return true;
  }
  return false;
}

bool isNameChar( char c )
{
  if( c >= '0' && c <= '9' ) {
    return true;
  }
  return isNameChar1( c );
}

bool splitNameWithIdx( const char *s, char *d0, char *d1, int &idx, const char **eptr )
{
  const char *ep;
  if( !eptr ) {
    eptr = &ep;
  }
  if( !s || !d0 || !d1 ) {
    *eptr = nullptr;
    return false;
  }

  skip_ws( s );

  d0[0] = d1[0] = '\0';
  char *d = d0;
  unsigned b_len = 0, max_l = maxSimpleNameLength;
  bool first_name = true;
  idx = -1;
  *eptr = s;

  // eat name
  if( ! isNameChar1( *s ) ) {
    return false;
  }
  char last_c = *s++;
  d[b_len++] = last_c;

  for( char c; (c = *s) != '\0' ; ++s, last_c = c ) {
    *eptr = s;
    if( b_len >= max_l-1 ) {
      d0[0] = d1[0] = '\0'; return false;
    }

    if( c == '.' ) {
      if( last_c == '.' ) {
        d0[0] = d1[0] = '\0'; return false;
      }
      if( first_name ) {
        first_name = false;
        d[b_len] = '\0'; d = d1; b_len = 0; max_l = maxExprNameLength;
        continue;
      }
      d[b_len++] = c;
      continue;
    }

    if( ! isNameChar( *s )  ) {
      break;
    }
    d[b_len++] = c;
  }
  d[b_len] = '\0';

  skip_ws( s ); *eptr = s;

  if( *s != '[' ) { // only name
    return true;
  }

  ++s; skip_ws( s );

  if( *s == '*' && *(s+1) == ']' ) {
    idx = -2;
    *eptr = s+2;
    return true;
  }
  if( *s == '@' && *(s+1) == ']' ) {
    idx = -3;
    *eptr = s+2;
    return true;
  }

  // convert decimal index
  const char *epd;
  int v = (int)strtol( s, (char**)( &epd ), 0 );
  if( v < 0 ) {
    *eptr = s;
    return false;
  }

  s = epd;

  skip_ws( s );
  if( *s != ']' ) {
    *eptr = s;
    return false;
  }
  ++s; *eptr = s; idx = v;

  return true;
}

ReturnCode oxc::run_periodic( const RunLoopData &rld, run_periodic_fun fun, void *data )
{
  if( rld.t_all < 1 ) {
    return rcErr;
  }

  RunLoopState rls;

  uint32_t tm0 { GET_OS_TICK() };
  const uint32_t tm00 { tm0 };

  break_flag = 0;

  for( ;  rls.tc < rld.t_all && !break_flag;  rls.tc += rld.t_step, ++rls.i ) {
    rls.tcm = GET_OS_TICK() - tm00;

    auto rc = fun( rls, rld, data );
    if( rc.isEnd() ) {
      break;
    }
    if( !rc.isOk () ) {
      break_flag = 20; break;
    }

    delay_ms_until_brk( &tm0, rld.t_step );
  }

  return break_flag ? rcErr : rcOk;
}

ReturnCode oxc::RunStageState::step( const RunLoopState &rls ) noexcept
{
  if( !rsd ) {
    return rcFatal;
  }
  changed = false;

  while( rls.tc >= end_stage ) {
    ++stage;
    if( stage >= rsd->durations.size() ) {
      return rcEnd;
    }
    start_stage = end_stage;
    end_stage  += rsd->durations[stage];
    changed = true;
  }

  tr  = rls.tc  - start_stage;
  trm = rls.tcm - start_stage;
  return rcOk;
}

