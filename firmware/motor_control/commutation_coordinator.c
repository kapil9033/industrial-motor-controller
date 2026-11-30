{
    // ... existing code ...

    // Function to coordinate commutation decision
    static commutation_command_t commutation_coordinator(const uint8_t hall_state, const control_state_t control_state) {
        // Validate Hall state
        if (!hall_transition_validator(hall_state)) {
            return (commutation_command_t){.phase_u = ROLE_FLOAT, .phase_v = ROLE_FLOAT, .phase_w = ROLE_FLOAT};
        }

        // Get sector from Hall state using existing mapping
        commutation_sector_t sector = commutation_map(hall_state);

        // Check safety state and control permission
        if (!is_safe(control_state)) {
            return (commutation_command_t){.phase_u = ROLE_FLOAT, .phase_v = ROLE_FLOAT, .phase_w = ROLE_FLOAT};
        }

        // Get commutation command for sector using existing lookup
        commutation_command_t command = commutation_command_lookup(sector);

        // Validate the returned command using commutation_command_validate()
        if (!commutation_command_validate(command)) {
            return (commutation_command_t){.phase_u = ROLE_FLOAT, .phase_v = ROLE_FLOAT, .phase_w = ROLE_FLOAT};
        }

        // Return commutation command if all checks pass
        return command;
    }
}
