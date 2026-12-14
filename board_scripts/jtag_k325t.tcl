# replay_jtag.tcl <cmds...> : for each command (D = DDR replay, H = self-test,
# R = re-arm, 0 = read only) shift it into USER1 and, for D/H, wait for the
# frame record. Prints "REC <cmd> <n> <232-bit hex>".
set cmds [expr {[llength $argv] ? $argv : {D}}]
set NBITS 232
proc field {hex hi lo} { set a [expr {(231 - $hi) / 4}]; set b [expr {(231 - $lo) / 4}]; return [expr 0x[string range $hex $a $b]] }
proc dr {cmd} { global NBITS; set o [string tolower [scan_dr_hw_jtag $NBITS -tdi [format %058x $cmd]]]; while {[string length $o] < 58} {set o "0$o"}; return $o }
proc stable_read {} { for {set i 0} {$i < 10} {incr i} { set a [dr 0]; set b [dr 0]; if {[string range $a 0 49] eq [string range $b 0 49]} { return $b } }; error "JTAG record never stable" }
open_hw_manager
connect_hw_server -url localhost:3121
set target ""
for {set k 0} {$k < 6 && $target eq ""} {incr k} {
  after 2000; catch {refresh_hw_server}
  foreach t [get_hw_targets] { if {[catch {open_hw_target $t}]} continue; foreach d [get_hw_devices] { if {[string match -nocase *xc7k325t* $d]} {set target $t} }; close_hw_target; if {$target ne ""} break }
}
if {$target eq ""} { puts NO_K325T; exit 1 }
open_hw_target -jtag_mode on $target
run_state_hw_jtag RESET; run_state_hw_jtag IDLE
scan_ir_hw_jtag 6 -tdi 02
set n 0
foreach c $cmds {
  incr n
  if {$c eq "0"} { puts "REC 0 $n [stable_read]"; continue }
  set seq0 [field [stable_read] 223 216]
  dr [scan $c %c]
  if {$c eq "R"} { after 50; continue }
  if {$c eq "Q"} { after 50; puts "REC Q $n [stable_read]"; continue }
  set t0 [clock milliseconds]
  while 1 {
    after 5
    set r [stable_read]
    if {(([field $r 231 228] >> 3) & 1) == 0 && [field $r 223 216] != $seq0} break
    if {[clock milliseconds] - $t0 > 3000} { puts "TIMEOUT $c $n $r"; break }
  }
  puts "REC $c $n $r"
  after 20
}
close_hw_target; disconnect_hw_server
