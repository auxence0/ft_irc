#pragma once

#include <csignal>
#include <cstring>


extern volatile	sig_atomic_t	g_signal_status;

void	handle_signal(int sig);
void	init_signal();