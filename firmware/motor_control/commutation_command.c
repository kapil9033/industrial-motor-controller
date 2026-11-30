{
    // Define phase identifiers
    typedef enum {
        PHASE_U, PHASE_V, PHASE_W
    } phase_identifier_t;

    // Define phase roles
    typedef enum {
        ROLE_SOURCE, ROLE_SINK, ROLE_FLOAT
    } phase_role_t;

    // Define commutation command structure
    typedef struct {
        phase_identifier_t phase_u;
        phase_identifier_t phase_v;
        phase_identifier_t phase_w;
    } commutation_command_t;

    // Define commutation step identifiers
    typedef enum {
        STEP_0, STEP_60, STEP_120, STEP_180, STEP_240, STEP_300
    } commutation_step_t;

    // Define error status for commutation command
    typedef enum {
        COMMUTATION_COMMAND_ERROR
    } commutation_command_error_t;

    // Implement lookup function for commutation command
    static commutation_command_t commutation_command_lookup(const commutation_step_t step) {
        // Map step to commutation command
        switch (step) {
            case STEP_0: return (commutation_command_t){.phase_u = PHASE_U, .phase_v = PHASE_V, .phase_w = PHASE_W};
            case STEP_60: return (commutation_command_t){.phase_u = PHASE_W, .phase_v = PHASE_U, .phase_w = PHASE_V};
            case STEP_120: return (commutation_command_t){.phase_u = PHASE_V, .phase_v = PHASE_W, .phase_w = PHASE_U};
            case STEP_180: return (commutation_command_t){.phase_u = PHASE_U, .phase_v = PHASE_V, .phase_w = PHASE_W};
            case STEP_240: return (commutation_command_t){.phase_u = PHASE_W, .phase_v = PHASE_U, .phase_w = PHASE_V};
            case STEP_300: return (commutation_command_t){.phase_u = PHASE_V, .phase_v = PHASE_W, .phase_w = PHASE_U};
            default: return (commutation_command_t){.phase_u = PHASE_U, .phase_v = PHASE_V, .phase_w = PHASE_W};
        }
    }

    // Add validation function for commutation_command_t
    // A valid command must assign exactly one SOURCE, one SINK and one FLOAT across U, V and W
    bool is_valid_command(const commutation_command_t command) {
        int source_count = 0, sink_count = 0, float_count = 0;
        if (command.phase_u == ROLE_SOURCE) source_count++;
        if (command.phase_u == ROLE_SINK) sink_count++;
        if (command.phase_u == ROLE_FLOAT) float_count++;
        if (command.phase_v == ROLE_SOURCE) source_count++;
        if (command.phase_v == ROLE_SINK) sink_count++;
        if (command.phase_v == ROLE_FLOAT) float_count++;
        if (command.phase_w == ROLE_SOURCE) source_count++;
        if (command.phase_w == ROLE_SINK) sink_count++;
        if (command.phase_w == ROLE_FLOAT) float_count++;
        return (source_count == 1 && sink_count == 1 && float_count == 1);
    }

    // Ensure lookup results clearly distinguish
    static commutation_command_t commutation_command_get(const commutation_step_t step) {
        if (step == STEP_0) {
            return (commutation_command_t){.phase_u = PHASE_U, .phase_v = PHASE_V, .phase_w = PHASE_W};
        } else if (step == STEP_60) {
            return (commutation_command_t){.phase_u = PHASE_W, .phase_v = PHASE_U, .phase_w = PHASE_V};
        } else if (step == STEP_120) {
            return (commutation_command_t){.phase_u = PHASE_V, .phase_v = PHASE_W, .phase_w = PHASE_U};
        } else if (step == STEP_180) {
            return (commutation_command_t){.phase_u = PHASE_U, .phase_v = PHASE_V, .phase_w = PHASE_W};
        } else if (step == STEP_240) {
            return (commutation_command_t){.phase_u = PHASE_W, .phase_v = PHASE_U, .phase_w = PHASE_V};
        } else if (step == STEP_300) {
            return (commutation_command_t){.phase_u = PHASE_V, .phase_v = PHASE_W, .phase_w = PHASE_U};
        } else {
            return (commutation_command_t){.phase_u = PHASE_U, .phase_v = PHASE_V, .phase_w = PHASE_W};
        }
    }
}
