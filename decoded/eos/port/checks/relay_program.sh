#!/bin/bash
# Checks the program owi-relay (relay/Main.cpp) as a whole, on 127.0.0.1 with a free port:
# the key file's errors, --new-key, a host and a guest, SIGHUP, SIGTERM, and that the log holds
# neither a key nor a code; the limit of open files the relay gives itself; and the open files the
# service file allows. Called by the net group of run-checks.sh.
# Usage: relay_program.sh BUILD   (BUILD holds owi-relay, or the build tree that does)
# Every process it starts is ended by its id, also when the check fails.

set -u

build=${1:?usage: relay_program.sh BUILD}
if [ -x "$build/owi-relay" ]; then
  exe=$build/owi-relay
elif [ -x "$build/decoded/eos/port/owi-relay" ]; then
  exe=$build/decoded/eos/port/owi-relay
else
  echo "relay_program: owi-relay is not built in $build" >&2
  exit 1
fi

work=$build/relay-check
rm -rf "$work"
mkdir -p "$work" || exit 1

relay_pid=
cleanup() {
  if [ -n "$relay_pid" ]; then
    kill "$relay_pid" 2>/dev/null
    wait "$relay_pid" 2>/dev/null
  fi
  exec 3>&- 2>/dev/null
  exec 4>&- 2>/dev/null
  rm -rf "$work"
}
trap cleanup EXIT

fail() {
  echo "relay_program: FAILED: $*" >&2
  exit 1
}

# The first of the output the relay gives after it is started, or nothing.
port_of_log() {
  sed -n 's/.*listening on port \([0-9]*\),.*/\1/p' "$1" | head -n 1
}

# The bytes of a 32-bit little-endian number, as printf format escapes.
le32() {
  printf '\\x%02x\\x%02x\\x%02x\\x%02x' $(($1 & 255)) $((($1 >> 8) & 255)) \
    $((($1 >> 16) & 255)) $((($1 >> 24) & 255))
}

# Writes a host's or a guest's first message to descriptor 3: type, then the content. A RelayHost
# is "EOSR", protocol 1, the key and the code; a RelayJoin is "EOSR", protocol 1 and the code.
send_host() {
  local key=$1 code=$2
  local n=$((1 + 4 + 2 + 1 + ${#key} + 1 + ${#code}))
  printf "$(le32 $n)\\x40EOSR\\x01\\x00\\x$(printf %02x ${#key})%s\\x$(printf %02x ${#code})%s" \
    "$key" "$code" >&3
}
send_join() {
  local code=$1
  local n=$((1 + 4 + 2 + 1 + ${#code}))
  printf "$(le32 $n)\\x41EOSR\\x01\\x00\\x$(printf %02x ${#code})%s" "$code" >&4
}

# Reads what the relay sends on a connection for up to two seconds.
reply_of() {
  timeout 2 cat <&"$1" > "$work/reply.bin" 2>/dev/null
  od -An -tx1 "$work/reply.bin" | tr -d ' \n'
  echo
}

# 1. The key file and the command line.
"$exe" > "$work/none.log" 2>&1
[ $? -eq 2 ] || fail "no --keys must end with status 2"
"$exe" --keys "$work/missing.txt" --port 0 > "$work/missing.log" 2>&1
[ $? -eq 1 ] || fail "a missing key file must end with status 1"
: > "$work/empty.txt"
chmod 600 "$work/empty.txt"
"$exe" --keys "$work/empty.txt" --port 0 > "$work/empty.log" 2>&1
[ $? -eq 1 ] || fail "an empty key file must end with status 1"
printf '# only a comment\n' > "$work/comment.txt"
chmod 600 "$work/comment.txt"
"$exe" --keys "$work/comment.txt" --port 0 > "$work/comment.log" 2>&1
[ $? -eq 1 ] || fail "a key file without a key must end with status 1"
key_short=ABCDEFGHIJKLMNO
printf '%s\n' "$key_short" > "$work/short.txt"
chmod 600 "$work/short.txt"
"$exe" --keys "$work/short.txt" --port 0 > "$work/short.log" 2>&1
[ $? -eq 1 ] || fail "a key of 15 characters must end with status 1"
"$exe" --keys > /dev/null 2>&1
[ $? -eq 2 ] || fail "--keys without a value must end with status 2"
"$exe" --keys "$work/short.txt" --bogus > /dev/null 2>&1
[ $? -eq 2 ] || fail "an unknown option must end with status 2"
"$exe" --help > /dev/null 2>&1
[ $? -eq 0 ] || fail "--help must end with status 0"

# A key file that others can read is refused.
key_one=$("$exe" --new-key)
key_two=$("$exe" --new-key)
printf '%s\n# a second key\n%s\n' "$key_one" "$key_two" > "$work/keys.txt"
chmod 644 "$work/keys.txt"
"$exe" --keys "$work/keys.txt" --port 0 > "$work/readable.log" 2>&1
[ $? -eq 1 ] || fail "a key file that others can read must end with status 1"
chmod 600 "$work/keys.txt"

# 2. --new-key: 32 characters of the alphabet, a new one each time.
for i in 1 2 3; do
  key=$("$exe" --new-key)
  [ ${#key} -eq 32 ] || fail "--new-key must print 32 characters"
  case $key in
    *[!ABCDEFGHJKMNPQRSTUVWXYZ23456789]*) fail "--new-key printed a character outside the alphabet" ;;
  esac
done
[ "$key_one" != "$key_two" ] || fail "--new-key printed the same key twice"

# 3. The relay: started on a free port, a host with a wrong key, a host and a guest.
"$exe" --keys "$work/keys.txt" --port 0 --bind 127.0.0.1 > "$work/relay.log" 2>&1 &
relay_pid=$!
port=
for _ in $(seq 1 100); do
  port=$(port_of_log "$work/relay.log")
  [ -n "$port" ] && break
  sleep 0.05
done
[ -n "$port" ] || fail "the relay did not name its port in the log"

exec 3<>"/dev/tcp/127.0.0.1/$port" || fail "cannot connect to the relay"
send_host "not-the-relay-key" "ABCDEF"
answer=$(reply_of 3)
case $answer in
  *$(printf '%s' 'Wrong relay key.' | od -An -tx1 | tr -d ' \n')*) ;;
  *) fail "a wrong key must be refused with its text" ;;
esac
exec 3>&-

# The host stays connected: its answer is read for two seconds, which is when it is ready.
exec 3<>"/dev/tcp/127.0.0.1/$port" || fail "cannot connect to the relay"
send_host "$key_one" "QWERTY"
host_answer=$(reply_of 3)
case $host_answer in
  0100000042*) ;;
  *) fail "a host with the key must be told the game is open, got $host_answer" ;;
esac

exec 4<>"/dev/tcp/127.0.0.1/$port" || fail "cannot connect to the relay"
send_join "QWERTY"
guest_answer=$(reply_of 4)
case $guest_answer in
  0100000042*) ;;
  *) fail "a guest with the code must be told the game is ready, got $guest_answer" ;;
esac
exec 4>&-
exec 3>&-
sleep 0.2

# A guest with a wrong code is refused, the text of the relay.
exec 4<>"/dev/tcp/127.0.0.1/$port" || fail "cannot connect to the relay"
send_join "ZZZZZZ"
answer=$(reply_of 4)
exec 4>&-
case $answer in
  *$(printf '%s' 'No game with this code.' | od -An -tx1 | tr -d ' \n')*) ;;
  *) fail "a wrong code must be refused with its text" ;;
esac

# 4. SIGHUP: a key file that is wrong keeps the keys; a right one is read again.
printf 'too short\n' > "$work/bad.txt"
chmod 600 "$work/bad.txt"
cp "$work/bad.txt" "$work/keys.txt"
kill -HUP "$relay_pid"
sleep 0.3
grep -q "keys not read again, the keys in force stay" "$work/relay.log" \
  || fail "a wrong key file at SIGHUP must give a line"
kill -0 "$relay_pid" 2>/dev/null || fail "a wrong key file at SIGHUP must not stop the relay"
printf '%s\n%s\n' "$key_one" "$key_two" > "$work/keys.txt"
chmod 600 "$work/keys.txt"
kill -HUP "$relay_pid"
sleep 0.3
grep -q "keys read again: 2 keys" "$work/relay.log" || fail "SIGHUP must read the key file again"

# 5. SIGTERM: the relay ends with status 0 and says so.
kill -TERM "$relay_pid"
wait "$relay_pid"
status=$?
relay_pid=
[ "$status" -eq 0 ] || fail "SIGTERM must end the relay with status 0, got $status"
grep -q "owi-relay stopped" "$work/relay.log" || fail "the log must say that the relay stopped"

# 6. The log holds neither a key nor a code.
for secret in "$key_one" "$key_two" "QWERTY" "ZZZZZZ" "not-the-relay-key"; do
  grep -q -- "$secret" "$work/relay.log" && fail "the log holds a key or a code"
done
grep -q "game 1 opened: address 127.0.0.1, key line 1" "$work/relay.log" \
  || fail "the log must name the game, its address and the key's line"
grep -q "refused, address 127.0.0.1: Wrong relay key." "$work/relay.log" \
  || fail "the log must give the refusal and its reason"

# 7. The relay raises its own limit of open files to what it may hold: its connections, 200 more
# that are told it is full, as many again that are still being closed, and 16 to spare for its own
# (standard input and output, the listening socket, the key file, a connection just accepted).
wanted=$((2 * (500 + 200) + 16))

# Starts the relay with a soft limit and, when given, a hard limit of open files, and waits for its
# port. Sets relay_pid and port; the log is $work/limit.log.
start_limited() {
  local soft=$1 hard=${2:-}
  : > "$work/limit.log"
  (
    ulimit -Sn "$soft" || exit 1
    if [ -n "$hard" ]; then ulimit -Hn "$hard" || exit 1; fi
    exec "$exe" --keys "$work/keys.txt" --port 0 --bind 127.0.0.1
  ) > "$work/limit.log" 2>&1 &
  relay_pid=$!
  port=
  for _ in $(seq 1 100); do
    port=$(port_of_log "$work/limit.log")
    [ -n "$port" ] && break
    sleep 0.05
  done
  [ -n "$port" ] || fail "the relay did not start with the limits $soft ${hard:-(the own hard limit)}"
}
# The soft and the hard limit of open files of the running relay.
limits_of_relay() {
  awk '/^Max open files/ { print $4, $5 }' "/proc/$relay_pid/limits"
}
stop_limited() {
  kill -TERM "$relay_pid"
  wait "$relay_pid"
  local status=$?
  relay_pid=
  [ "$status" -eq 0 ] || fail "SIGTERM must end the relay with status 0, got $status"
}
# Whether the own hard limit is at least a number.
hard_allows() {
  local hard
  hard=$(ulimit -Hn)
  [ "$hard" = unlimited ] || [ "$hard" -ge "$1" ]
}
own_hard=$(awk '/^Max open files/ { print $5 }' /proc/self/limits)

# a) A shell's usual soft limit of 1024: raised to the wanted number, without a line.
if hard_allows "$wanted"; then
  start_limited 1024
  got=$(limits_of_relay)
  [ "$got" = "$wanted $own_hard" ] \
    || fail "a soft limit of 1024 must be raised to $wanted with the hard limit $own_hard, got $got"
  stop_limited
  sed -n 2p "$work/limit.log" | grep -q "owi-relay stopped" \
    || fail "a limit that is enough must give no line about the files"
else
  echo "relay_program: the hard limit of open files is below $wanted, the raise to it is left out"
fi

# b) A hard limit of 1024: raised to that, the relay runs and says once what it lacks.
start_limited 512 1024
got=$(limits_of_relay)
[ "$got" = "1024 1024" ] || fail "a hard limit of 1024 must give a soft limit of 1024, got $got"
exec 4<>"/dev/tcp/127.0.0.1/$port" || fail "cannot connect to the relay with 1024 files"
send_join "ZZZZZZ"
answer=$(reply_of 4)
exec 4>&-
case $answer in
  *$(printf '%s' 'No game with this code.' | od -An -tx1 | tr -d ' \n')*) ;;
  *) fail "with 1024 files a wrong code must be refused with its text" ;;
esac
stop_limited
line="the relay may open 1024 files and wants $wanted:"
sed -n 2p "$work/limit.log" | grep -q "$line" \
  || fail "too few files must give a line after the start line, with 1024 and $wanted"
[ "$(grep -c "files and wants" "$work/limit.log")" -eq 1 ] \
  || fail "the line about the files must be written once"

# c) A soft limit above the wanted number stays as it is.
if hard_allows $((wanted + 1)); then
  start_limited $((wanted + 1))
  got=$(limits_of_relay)
  [ "$got" = "$((wanted + 1)) $own_hard" ] \
    || fail "a soft limit of $((wanted + 1)) must stay, got $got"
  stop_limited
  sed -n 2p "$work/limit.log" | grep -q "owi-relay stopped" \
    || fail "a limit that is high enough must give no line about the files"
else
  echo "relay_program: the hard limit of open files is not above $wanted, a higher soft limit is left out"
fi

# 8. The service allows the relay as many.
service=$(dirname "$0")/../relay/owi-relay.service
files=$(sed -n 's/^LimitNOFILE=\([0-9]*\)$/\1/p' "$service")
[ -n "$files" ] && [ "$files" -ge "$wanted" ] \
  || fail "the service must allow the open files of 500 connections"

echo "relay_program: key file errors, --new-key, host and guest, SIGHUP, SIGTERM, log, open files: ok"
