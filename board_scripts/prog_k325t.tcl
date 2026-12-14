# prog_k325t.tcl <bit> : program the xc7k325t on whichever JTAG target holds it
open_hw_manager
connect_hw_server -url localhost:3121
set target ""
for {set k 0} {$k < 6 && $target eq ""} {incr k} {
  after 2000; catch {refresh_hw_server}
  foreach t [get_hw_targets] { if {[catch {open_hw_target $t}]} continue; foreach d [get_hw_devices] { if {[string match -nocase *xc7k325t* $d]} {set target $t} }; close_hw_target; if {$target ne ""} break }
}
if {$target eq ""} { puts NO_K325T; exit 1 }
open_hw_target $target
set dev [lindex [get_hw_devices xc7k325t*] 0]
current_hw_device $dev
set_property PROGRAM.FILE [lindex $argv 0] $dev
program_hw_devices $dev
refresh_hw_device $dev
puts "DONE_PIN=[get_property REGISTER.CONFIG_STATUS.BIT14_DONE_PIN $dev]"
puts "EOS=[get_property REGISTER.CONFIG_STATUS.BIT04_END_OF_STARTUP_STATUS $dev]"
puts "DCI=[get_property REGISTER.CONFIG_STATUS.BIT03_DCI_MATCH $dev]"
close_hw_target; disconnect_hw_server
