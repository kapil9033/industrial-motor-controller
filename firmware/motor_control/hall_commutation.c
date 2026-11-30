{
    // ... existing code ...

    // Function to map Hall state to commutation command
    static commutation_command_t hall_to_commutation(const uint8_t hall_state) {
        // Map Hall state to sector using existing mapping
        commutation_sector_t sector = commutation_map(hall_state);

        // Get commutation command for sector using existing lookup
        commutation_command_t command = commutation_command_lookup(sector);

        // Return command and status
        return (command, STATUS_SUCCESS);
    }
}