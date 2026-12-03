#include <oxc_auto.h>
#include <oxc_main.h>
#include <oxc_mpu6050.h>

using namespace oxc;
using namespace SMLRL;

USE_DIE4LED_ERROR_HANDLER;
BOARD_DEFINE_LEDS;

BOARD_CONSOLE_DEFINES;

const char* common_help_string = "App to use MPU6050 accel + gyro" NL;

// --- local commands;
DCL_CMD_REG( test0, 'T', " - test MPU6050"  );
DCL_CMD_REG( data0, 'D', " - data transmission 0"  );



I2C_HandleTypeDef i2ch;
DevI2C i2cd( &i2ch, 0 );
MPU6050 accel( i2cd );


int main(void)
{
  BOARD_PROLOG;

  UVAR_t = 1000;
  UVAR_n = 10;

  i2c_default_init( i2ch /*, 400000 */ );
  i2c_dbg = &i2cd;
  i2c_client_def = &accel;

  BOARD_POST_INIT_BLINK;

  pr( NL "##################### " PROJ_NAME NL );

  srl.re_ps();

  accel.init();
  accel.setAccScale( MPU6050::ACC_scale::accs_8g );
  accel.setDLP( MPU6050::DLP_BW::bw_44 );
  delay_ms( 50 );

  oxc_add_aux_tick_fun( led_task_nortos );

  std_main_loop_nortos( &srl, nullptr );

  return 0;
}


struct Data_MPU
{
  int16_t adata[MPU6050::mpu6050_alldata_sz];
};

void get_print_MPU( Data_MPU *d, uint32_t tc )
{
  if( !d ) { return; }

  std::ranges::fill( d->adata, 0 );
  accel.getAll( d->adata );

  std_out  << FmtInt( tc,  8 ) << ' ';
  for( auto v : d->adata ) {
    std_out << (int)(v) << ' ';
  }

  std_out << NL;
}

ReturnCode run_loop( const RunLoopState &rls, const RunLoopData &rld, void *data )
{
  if( !data ) {
    return rcFatal;
  }

  auto d = static_cast<Data_MPU*>(data);

  get_print_MPU( d, rls.tc );

  return rcOk;
}



// TEST0
CMD_FUNCTION( test0 )
{
  int n = arg2long_d( 1, argc, argv, UVAR_n, 0 );
  uint32_t t_step = UVAR_t;

  std_out << NL "# Test0: n= " << n << " t= " << t_step << NL;

  struct Data_MPU d;
  // accel.sleep();
  i2cd.resetDev();
  accel.setDLP( MPU6050::DLP_BW::bw_10 );
  accel.init();

  RunLoopData  run_loop_data( t_step, Amount( n ) );

  auto rc = run_periodic( run_loop_data, run_loop, &d );

  return rc.isOk() ? 0 : 2;
}



CMD_FUNCTION( data0 )
{
  struct Data_MPU d;
  auto tc = HAL_GetTick();

  get_print_MPU( &d, tc );

  return 0;
}



