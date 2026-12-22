import math

GRANULARITY = 2 ** -10
SCALING_FACTOR = 2 / GRANULARITY 
line_char_count = 0
line_char_max = 48
decrement_item = 0

NUMBER_OF_ARRAY_ENTRIES = 139
MICROSTEP_PERIOD = 20 # microseconds # CRITICAL TODO Find the real period later
# PHASE_INDUCTANCE =  # nanoHenries TODO Use this
# PHASE_RESISTANCE =  # Ohms TODO Use this

sin_array = []
cos_array = []

running_exact_A_durations_count = 0
running_exact_B_durations_count = 0
running_rounded_A_durations_count = 0
running_rounded_B_durations_count = 0
current_rounded_A_duration = 0
current_rounded_B_duration = 0

# TODO Adapt this module to take any math function list as an argument instead of hardcoding operations in the loops

with open("sinusoids.h", "w") as f:
    for i in range(NUMBER_OF_ARRAY_ENTRIES):
        if (i == 0):
            print("const int16_t SIN_ARRAY [", file = f, end = "")
            print(NUMBER_OF_ARRAY_ENTRIES, file = f, end = "")
            print("] = {", file = f)
            print("\t", file = f, end = "")

        current_sinusoid_value = math.ceil((SCALING_FACTOR - 1) * math.sin(2 * math.pi * i / NUMBER_OF_ARRAY_ENTRIES))
        sin_array.append(current_sinusoid_value)
        decrement_item = abs(current_sinusoid_value)
        line_char_count += 3 # '\t', ',', ' ', and one digit of a number are always present on the printout for each array value
        line_char_count += 1 if current_sinusoid_value < 0 else 0
        while(decrement_item > 9):
            line_char_count += 1 if decrement_item / 10 >= 1 else 0
            decrement_item /= 10

        if (line_char_count > line_char_max):
            print(file = f)
            line_char_count = 4
            print("\t", file = f, end = "")

        print(current_sinusoid_value, file = f, end="")

        if (i != (NUMBER_OF_ARRAY_ENTRIES - 1)):
            print(", ", file = f, end="")

        if (i == (NUMBER_OF_ARRAY_ENTRIES - 1)):
            print("};", file = f, end="\r\n")
    for i in range(NUMBER_OF_ARRAY_ENTRIES):
        if (i == 0):
            print("const int16_t COS_ARRAY [", file = f, end = "")
            print(NUMBER_OF_ARRAY_ENTRIES, file = f, end = "")
            print("] = {", file = f)

        current_sinusoid_value = math.ceil((SCALING_FACTOR - 1) * math.cos(2 * math.pi * i / NUMBER_OF_ARRAY_ENTRIES))
        cos_array.append(current_sinusoid_value)
        decrement_item = abs(current_sinusoid_value)
        line_char_count += 3 # '\t', ',', ' ', and one digit of a number are always present on the printout for each array value
        line_char_count += 1 if current_sinusoid_value < 0 else 0
        while(decrement_item > 9):
            line_char_count += 1 if decrement_item / 10 >= 1 else 0
            decrement_item /= 10

        if (line_char_count > line_char_max):
            print(file = f)
            line_char_count = 4
            print("\t", file = f, end = "")

        print(current_sinusoid_value, file = f, end="")

        if (i != (NUMBER_OF_ARRAY_ENTRIES - 1)):
            print(", ", file = f, end="")

        if (i == (NUMBER_OF_ARRAY_ENTRIES - 1)):
            print("};", file = f, end="\r\n")

    for i in range(NUMBER_OF_ARRAY_ENTRIES):
            if (i == 0):
                print("const int8_t MICROSTEP_DURATIONS_A [", file = f, end = "")
                print(NUMBER_OF_ARRAY_ENTRIES, file = f, end = "")
                print("] = {", file = f)
    
            current_microstep_duration_value_A = MICROSTEP_PERIOD * sin_array[i] / SCALING_FACTOR       # Scale the "On" time of the phase "A" PWM by the amount of current 
                                                                                                        # across the motor coils that is desired at this timestep
                                                                                                        # TODO Account for motor inductance and resistance
            
            # Corrects for rounding drift when truncating the time values for portions of a time period
            current_rounded_A_duration = int(current_microstep_duration_value_A) + int(running_exact_A_durations_count) - running_rounded_A_durations_count

            running_exact_A_durations_count += current_microstep_duration_value_A
            running_rounded_A_durations_count += current_rounded_A_duration

            # Format the printed array for visibility by recording character count and limiting line length
            decrement_item = abs(current_rounded_A_duration)
            line_char_count += 3 # '\t', ',', ' ', and one digit of a number are always present on the printout for each array value
            line_char_count += 1 if current_rounded_A_duration < 0 else 0
            while(decrement_item > 9):
                line_char_count += 1 if decrement_item / 10 >= 1 else 0
                decrement_item /= 10
    
            if (line_char_count > line_char_max):
                print(file = f)
                line_char_count = 4
                print("\t", file = f, end = "")
    
            print(current_rounded_A_duration, file = f, end="")
    
            if (i != (NUMBER_OF_ARRAY_ENTRIES - 1)):
                print(", ", file = f, end="")
    
            if (i == (NUMBER_OF_ARRAY_ENTRIES - 1)):
                print("};", file = f, end="\r\n")
    
    for i in range(NUMBER_OF_ARRAY_ENTRIES):
            if (i == 0):
                print("const int8_t MICROSTEP_DURATIONS_B [", file = f, end = "")
                print(NUMBER_OF_ARRAY_ENTRIES, file = f, end = "")
                print("] = {", file = f)
    
            current_microstep_duration_value_B = MICROSTEP_PERIOD * cos_array[i] / SCALING_FACTOR       # Scale the "On" time of the phase "A" PWM by the amount of current 
                                                                                                        # across the motor coils that is desired at this timestep
                                                                                                        # TODO Account for motor inductance and resistance

            # Corrects for rounding drift when truncating the time values for portions of a time period
            current_rounded_B_duration = int(current_microstep_duration_value_B) + int(running_exact_B_durations_count) - running_rounded_B_durations_count

            running_exact_B_durations_count += current_microstep_duration_value_B
            running_rounded_B_durations_count += current_rounded_B_duration
            
            # Format the printed array for visibility by recording character count and limiting line length
            decrement_item = abs(current_rounded_B_duration)
            line_char_count += 3 # '\t', ',', ' ', and one digit of a number are always present on the printout for each array value
            line_char_count += 1 if current_rounded_B_duration < 0 else 0
            while(decrement_item > 9):
                line_char_count += 1 if decrement_item / 10 >= 1 else 0
                decrement_item /= 10
    
            if (line_char_count > line_char_max):
                print(file = f)
                line_char_count = 4
                print("\t", file = f, end = "")
    
            print(current_rounded_B_duration, file = f, end="")
    
            if (i != (NUMBER_OF_ARRAY_ENTRIES - 1)):
                print(", ", file = f, end="")
    
            if (i == (NUMBER_OF_ARRAY_ENTRIES - 1)):
                print("};", file = f, end="\r\n")