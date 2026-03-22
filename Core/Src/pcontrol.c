#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>

// ANSI Color Codes for beautiful terminal output
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

// P Controller Structure
typedef struct {
    double Kp;          // Proportional gain
    double setpoint;    // Desired value
    double output_min;  // Output saturation limits
    double output_max;
} PController;

// System Model (First-order process with delay simulation)
typedef struct {
    double current_value;
    double time_constant;
    double gain;
    double noise_level;
} Process;

// Initialize P Controller
void p_controller_init(PController* ctrl, double Kp, double setpoint,
                       double out_min, double out_max) {
    ctrl->Kp = Kp;
    ctrl->setpoint = setpoint;
    ctrl->output_min = out_min;
    ctrl->output_max = out_max;
    printf(CYAN "P Controller Initialized:\n" RESET);
    printf("  Kp (Proportional Gain): %.2f\n", Kp);
    printf("  Setpoint: %.2f\n", setpoint);
    printf("  Output Limits: [%.2f, %.2f]\n\n", out_min, out_max);
}

// Calculate P Controller Output
double p_controller_update(PController* ctrl, double measurement) {
    // Calculate error (difference between setpoint and measurement)
    double error = ctrl->setpoint - measurement;

    // Proportional term only
    double output = ctrl->Kp * error;

    // Output saturation (clamping)
    if (output > ctrl->output_max) output = ctrl->output_max;
    if (output < ctrl->output_min) output = ctrl->output_min;

    return output;
}

// Initialize Process Model
void process_init(Process* proc, double initial, double time_const,
                  double gain, double noise) {
    proc->current_value = initial;
    proc->time_constant = time_const;
    proc->gain = gain;
    proc->noise_level = noise;
}

// Update Process (Simulate first-order dynamics)
double process_update(Process* proc, double control_signal, double dt) {
    // Add random noise
    double noise = ((double)rand() / RAND_MAX - 0.5) * 2 * proc->noise_level;

    // First-order dynamics: tau * dy/dt + y = K * u
    // Discrete form: y_new = y_old + dt/tau * (K*u - y_old)
    double target = proc->gain * control_signal;
    proc->current_value += (dt / proc->time_constant) * (target - proc->current_value);
    proc->current_value += noise;

    return proc->current_value;
}

// Visualize system response with ASCII art
void visualize(double setpoint, double measurement, double control,
               double error, int iteration, int max_iter) {
    // Clear screen (Unix/Linux/Mac)
    printf("\033[2J\033[H");

    // Header
    printf(BOLD "╔════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(BOLD "║" GREEN "           P CONTROLLER REAL-TIME SIMULATION              " RESET BOLD "║\n" RESET);
    printf(BOLD "╠════════════════════════════════════════════════════════════════╣\n" RESET);

    // Progress bar
    int bar_width = 50;
    int filled = (iteration * bar_width) / max_iter;
    printf("║ Progress: [");
    for (int i = 0; i < bar_width; i++) {
        if (i < filled) printf(GREEN "█" RESET);
        else printf("░");
    }
    printf("] %3d%% ║\n", (iteration * 100) / max_iter);
    printf(BOLD "╠════════════════════════════════════════════════════════════════╣\n" RESET);

    // Numerical values
    printf("║ " CYAN "Setpoint:  " RESET "%8.3f  " YELLOW "│" RESET "  " CYAN "Measurement: " RESET "%8.3f    ║\n",
           setpoint, measurement);
    printf("║ " MAGENTA "Control:   " RESET "%8.3f  " YELLOW "│" RESET "  " RED "Error:       " RESET "%8.3f    ║\n",
           control, error);
    printf(BOLD "╠════════════════════════════════════════════════════════════════╣\n" RESET);

    // ASCII Chart for Setpoint vs Measurement
    printf("║ " BOLD "TREND VISUALIZATION:" RESET "                                          ║\n");
    printf("║ Setpoint:  " GREEN);
    int sp_pos = (int)((setpoint / 100.0) * 40) + 5;
    for (int i = 0; i < 50; i++) {
        if (i == sp_pos) printf("★");
        else if (i == 25) printf("|");
        else printf(" ");
    }
    printf(RESET "║\n");

    printf("║ Process:   ");
    int meas_pos = (int)((measurement / 100.0) * 40) + 5;
    for (int i = 0; i < 50; i++) {
        if (i == meas_pos) {
            if (fabs(error) < 2.0) printf(GREEN "●" RESET);  // Close to setpoint
            else if (fabs(error) < 10.0) printf(YELLOW "●" RESET);
            else printf(RED "●" RESET);
        }
        else if (i == sp_pos) printf("┊");
        else if (i == 25) printf("|");
        else printf(" ");
    }
    printf("║\n");

    // Control signal bar
    printf("║ Control:   ");
    int ctrl_bar = (int)((control + 50) / 100.0 * 40) + 5;
    for (int i = 0; i < 50; i++) {
        if (i == 25) printf("|");
        else if (i < ctrl_bar && i >= 5 && i <= 45) printf(MAGENTA "━" RESET);
        else printf(" ");
    }
    printf("║\n");

    // Error indicator
    printf("║ Error:     ");
    int err_bar = (int)((error + 50) / 100.0 * 40) + 5;
    for (int i = 0; i < 50; i++) {
        if (i == 25) printf("|");
        else if (i == err_bar) {
            if (fabs(error) < 1.0) printf(GREEN "▼" RESET);
            else printf(RED "▼" RESET);
        }
        else printf(" ");
    }
    printf("║\n");

    printf(BOLD "╚════════════════════════════════════════════════════════════════╝\n" RESET);
}

