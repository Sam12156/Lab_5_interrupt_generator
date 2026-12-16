# ECE 520/L Lab 5: Interrupt Generator

A custom AXI4-Lite IP for the Zybo Z7-10 that turns an input event into a level-triggered interrupt. The interrupt is routed to the Zynq PS interrupt controller (GIC).

## Register map

Base address: `0x43C0_0000`

| Offset | Register | Access | Description |
|---|---|---|---|
| `0x00` | FPGA_REV_REG | RO | FPGA revision, reads `0x5200_0004` |
| `0x04` | INT_EN_REG | RW | Bit 0: interrupt enable |
| `0x08` | INT_CLR_REG | WO | Bit 0: write 1 to clear the interrupt (one-clock pulse, self-clears) |
| `0x0C` | INT_STAT_REG | RO | Bit 0: current value of `int_out` |
| `0x10` | GEN_INT_REG | WO | Bit 0: write 1 to generate an event (one-clock pulse, self-clears) |
| `0x14` | SW_RST_REG | WO | Bit 0: software reset (defined in the lab spec) |

Unused and reserved bits read as 0.

## Repository layout

| Path | Contents |
|---|---|
| `int_gen_SJH/` | Vivado project for designing and simulating the interrupt generator module |
| `int_gen_SJH/int_gen_SJH.srcs/` | `interrupt_generator.v` and its testbench `tb_interrupt_generator.v` |
| `int_gen_SJH/ip_repo/interrupt_generator_1_0/` | Packaged AXI IP. The HDL is in `hdl/`, including the AXI-Lite testbench `tb_interrupt_generator_v1_0.v`. |
| `int_gen_soc_SJH/` | Vivado SoC project: block design with the Zynq PS and the custom IP, plus the exported `.xsa` |
| `int_gen_soc_SJH/int_gen_soc_vitis/` | Vitis workspace: platform `int_gen_plat` and application `int_gen_app` |
| `int_gen_soc_SJH/int_gen_soc_vitis/int_gen_app/src/helloworld.c` | Menu-driven test program |
| `images/` | Simulation waveforms |

## Simulation results

### Interrupt generator module (`tb_interrupt_generator`)

| `test_case` | What it checks |
|---|---|
| 0 | Reset held for 5 clock cycles clears `int_out` |
| 1 | `sig_in` high for 5 clocks with `int_en = 1` sets `int_out`. A clear while `sig_in` is still high shows only one event was detected. |
| 2 | `sig_in` high for 5 clocks with `int_en = 0` leaves `int_out` low |
| 3 | `int_out` stays high until `int_clr` is pulsed |

![Interrupt generator testbench waveform](images/tb_waveform.png)

### AXI-Lite IP (`tb_interrupt_generator_v1_0`)


![AXI-Lite testbench waveform](images/tb2_waveform.png)


### Menu commands

| Key | Action |
|---|---|
| `1` | Generate an interrupt (write GEN_INT_REG) |
| `2` | Enable interrupts |
| `3` | Disable interrupts |
| `4` | Clear the interrupt |
| `5` | Print registers and the interrupt count |
| `6` | Clear the interrupt counter |
| `h` | Show the menu |



## Author

Sammy Hamed. ECE 520/L, Fall 2026.
