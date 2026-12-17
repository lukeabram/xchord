#pragma once

#include <command_table.h>
#include <motor.h>
#include <tuner.h>

// Command groups for the CLI, one per object they act on. Harmonist registers
// them with CLI::add_commands().
CliCommandGroup tuner_commands(Tuner &tuner);
CliCommandGroup motor_commands(Motor &motor);
