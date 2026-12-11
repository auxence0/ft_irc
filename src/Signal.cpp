#include "../inc/Signal.hpp"

volatile	sig_atomic_t	g_signal_status = 0;


void	handle_signal(int sig) {
	(void)sig;
	g_signal_status = 1;
}

void	init_signal() {
	struct sigaction	sig;
	struct	sigaction	sig_ignore;

	std::memset(&sig, 0, sizeof(sig));
	sigemptyset(&sig.sa_mask);
	sig.sa_handler = handle_signal;
	sig.sa_flags = 0;
	sigaction(SIGINT, &sig, NULL);
	sigaction(SIGQUIT, &sig, NULL);

	std::memset(&sig_ignore, 0, sizeof(sig_ignore));
	sig_ignore.sa_handler = SIG_IGN;
	sigaction(SIGPIPE, &sig_ignore, NULL);
}