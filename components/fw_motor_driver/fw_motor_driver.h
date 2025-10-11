#ifndef FW_MOTOR_DRIVER_H
#define FW_MOTOR_DRIVER_H


void FW_motor_driver_init(void);
void FW_motor_stop();
void FW_motor_move_forward();
void FW_motor_move_backward();
void FW_motor_turn_left();
void FW_motor_turn_right();

#endif

