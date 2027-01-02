# SPDX-License-Identifier: GPL-3.0-or-later
# End to end: run the tool on stdin and compare exit code, stdout and stderr.
# cmake -DTOOL=<ale-address> -DWORK=<directory> -P tool_test.cmake

# run(<input> <exit code> <exact stdout> <stderr regex, or "" for none> <args>...)
function(run input code out err)
  file(WRITE "${WORK}/tool_input.txt" "${input}")
  execute_process(COMMAND "${TOOL}" ${ARGN}
    INPUT_FILE "${WORK}/tool_input.txt"
    RESULT_VARIABLE got_code OUTPUT_VARIABLE got_out ERROR_VARIABLE got_err)
  set(ok TRUE)
  if(NOT got_code STREQUAL code OR NOT got_out STREQUAL out)
    set(ok FALSE)
  elseif(err STREQUAL "" AND NOT got_err STREQUAL "")
    set(ok FALSE)
  elseif(NOT err STREQUAL "" AND NOT got_err MATCHES "${err}")
    set(ok FALSE)
  endif()
  if(NOT ok)
    message(SEND_ERROR "args '${ARGN}' input '${input}'\n"
      "want ${code} '${out}' /${err}/\ngot  ${got_code} '${got_out}' '${got_err}'")
  endif()
endfunction()

set(good "# test net\n\nALFA1 141b 3 7   # comment\r\nBRAVO2 141b 58 31\nALFA1 4538 3 7\n")
set(table "{\"ALFA1\": 103, \"BRAVO2\": 1887}\n")

run("${good}" 0 "" "" check)
run("${good}" 0 "${table}" "" table --self ALFA1)
run("" 0 "" "" check)

set(inside "inside one network, which C\\.4\\.5\\.4 does not allow")
set(between "only in calls between networks")
foreach(case "14;110;${inside}" "15;111;${between}")
  list(GET case 0 group)
  list(GET case 1 n)
  list(GET case 2 tail)
  set(clash "ALFA1 141b 3 ${group}\nBRAVO2 4538 3 7\n")
  set(warning "^line 2: warning: .*same on the air ${tail} \\(see line 1\\)\n$")
  run("${clash}" 0 "" "${warning}" check)
  run("${clash}" 0 "{\"ALFA1\": ${n}}\n" "${warning}" table --self ALFA1)
endforeach()

foreach(command "check" "table;--self;ALFA1")
  run("ALFA1 141b 3 7\n\nBRAVO2 141b 3 7\n" 1 ""
    "line 3: error: 141B 3/7 is given to both ALFA1 and BRAVO2 \\(see line 1\\)" ${command})
  run("ALFA1 141b 3 7\nALFA1 141b 3 8\n" 1 "" "line 2: error: ALFA1 has both" ${command})
  run("ALFA1 141b 59 0\n" 1 "" "line 1: error: .*kept for services" ${command})
  run("ALFA1 141b 60 0\n" 1 "" "line 1: error: .*never assigned" ${command})
  run("ALFA1 4538 3 16\n" 1 "" "line 1: error: .*group is outside 0..15" ${command})
  foreach(bad "+3" "-3" "3x" "0x3" "3.0" "3/7" "99999999999999999999")
    run("ALFA1 141b ${bad} 7\n" 1 "" "line 1: error: member is not a number" ${command})
    run("ALFA1 141b 3 ${bad}\n" 1 "" "line 1: error: group is not a number" ${command})
  endforeach()
  run("ALFA1 141b 3\n" 1 "" "line 1: error: expected" ${command})
  run("ALFA1 141b 3 7 9\n" 1 "" "line 1: error: expected" ${command})
  run("ALFA1 2g 3 7\n" 1 "" "line 1: error: kind must be" ${command})
endforeach()

# A malformed line and a duplicate are both reported, and no table is written.
run("ALFA1 141b 3 7\nBRAVO2 141b 3 7\nCHARLIE3\n" 1 ""
  "line 3: error: expected.*line 2: error: " table --self ALFA1)
run("${good}" 1 "" "error: station DELTA4 has no 141B entry" table --self DELTA4)
run("alfa1 141b 3 7\n" 1 "" "line 1: error: name alfa1" table --self alfa1)

set(usage "^usage: ")
run("" 2 "" "${usage}")
run("" 2 "" "${usage}" list)
run("" 2 "" "${usage}" check extra)
run("" 2 "" "${usage}" table)
run("" 2 "" "${usage}" table --self)
run("" 2 "" "${usage}" table ALFA1)
run("" 2 "" "${usage}" table --self ALFA1 extra)

# Input that cannot be read (a directory, a closed stdin) and output that cannot be written.
# run_sh(<redirection> <exit code> <stderr regex, or "" for none> <args>...)
function(run_sh redirect code err)
  execute_process(COMMAND "${SH}" -c "exec \"$0\" \"$@\" ${redirect}" "${TOOL}" ${ARGN}
    RESULT_VARIABLE got_code OUTPUT_VARIABLE got_out ERROR_VARIABLE got_err)
  set(ok TRUE)
  if(NOT got_code STREQUAL code OR NOT got_out STREQUAL "")
    set(ok FALSE)
  elseif(err STREQUAL "" AND NOT got_err STREQUAL "")
    set(ok FALSE)
  elseif(NOT err STREQUAL "" AND NOT got_err MATCHES "${err}")
    set(ok FALSE)
  endif()
  if(NOT ok)
    message(SEND_ERROR "args '${ARGN}' ${redirect}\n"
      "want ${code} '' /${err}/\ngot  ${got_code} '${got_out}' '${got_err}'")
  endif()
endfunction()

find_program(SH sh)
if(SH)
  set(unreadable "^error: cannot read the input\n$")
  foreach(redirect "< /" "<&-")
    run_sh("${redirect}" 1 "${unreadable}" check)
    run_sh("${redirect}" 1 "${unreadable}" table --self ALFA1)
  endforeach()
  run_sh("< /dev/null" 0 "" check)
  run_sh("< /dev/null" 1 "^error: station ALFA1 has no 141B entry\n$" table --self ALFA1)
  if(EXISTS /dev/full)
    file(WRITE "${WORK}/tool_input.txt" "${good}")
    run_sh("< \"${WORK}/tool_input.txt\" > /dev/full" 1 "^error: cannot write the table\n$"
      table --self ALFA1)
  endif()
endif()
