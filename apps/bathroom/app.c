#include "app_common.h"

CONFIG_GENERIC_INIT();

#define MON_LOAD_THRS_US 1000
static uint32_t mon_load_sw_cnt[2] = {0}, mon_load_sw_time = 0;

void main(void)
{
	GENERIC_INIT_0();
	GENERIC_INIT();

	// OUT
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1; // LED
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOD, &GPIO_InitStruct);

	// ван-туал
	// -TRBS3 sens/D3 ctrl
	// -TRBS2 sens/D2 ctrl
	// - D1 ctrl
	// - D0 ctrl

	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_13 | GPIO_Pin_14; // D0, D2, D3
	GPIO_Init(GPIOB, &GPIO_InitStruct);

	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_15; // D1
	GPIO_Init(GPIOC, &GPIO_InitStruct);

	// IN
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11; // TRBS2, TRBS3
	GPIO_Init(GPIOB, &GPIO_InitStruct);

	OD_PERSIST_COMM.x1016_consumerHeartbeatTime[0] = (1 /* master ID */ << 16) | 5000;

	spi_common_init();
	adc_init();
	aht21_init();

	for(;;)
	{
		CAN_LOOP_PRE()
		{
			GENERIC_LED_FLASH();

			if(adc_track())
			{
			}
			if(aht21.exist) aht21_poll(diff_ms);

			{
				mon_load_sw_time += diff_us;
				if(mon_load_sw_time >= 40000) // 2half-period
				{
					static uint8_t sw_state_prev = 0;
					OD_RAM.x6107_sw_state.sw_state = ((mon_load_sw_cnt[0] > MON_LOAD_THRS_US) << 0) | //
													 ((mon_load_sw_cnt[1] > MON_LOAD_THRS_US) << 1);  //
					if(sw_state_prev != OD_RAM.x6107_sw_state.sw_state)
					{
						sw_state_prev = OD_RAM.x6107_sw_state.sw_state;
						CO_TPDOsendRequest(&CO->TPDO[0]);
					}
					mon_load_sw_time = 0;
					memset(mon_load_sw_cnt, 0, sizeof(mon_load_sw_cnt));
				}
				if(!(PIN_GET_(GPIOB, 10))) mon_load_sw_cnt[0] += diff_us; //
				if(!(PIN_GET_(GPIOB, 11))) mon_load_sw_cnt[1] += diff_us; //
			}

			PIN_WR_(GPIOB, 2, OD_RAM.x7000_sw_ctrl.sw_ctrl & (1 << 0));	 //
			PIN_WR_(GPIOC, 15, OD_RAM.x7000_sw_ctrl.sw_ctrl & (1 << 1)); //
			PIN_WR_(GPIOB, 13, OD_RAM.x7000_sw_ctrl.sw_ctrl & (1 << 2)); //
			PIN_WR_(GPIOB, 14, OD_RAM.x7000_sw_ctrl.sw_ctrl & (1 << 3)); //
		}
		CAN_LOOP_POST()
	}
}