#!/usr/bin/env bash
# Build the Java SDK and run one example.
#
#   ./run.sh ListMotions 192.168.5.2:50051
#   ./run.sh VideoOpen 192.168.5.2
#
# Requires JDK 17+ and Maven 3.8+ on PATH (or JAVA_HOME / MVN set).
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${HERE}"

MVN="${MVN:-mvn}"
MAIN="${1:-ListMotions}"
shift || true

if ! command -v "${MVN}" >/dev/null 2>&1; then
  echo "error: Maven not found (looked for '${MVN}'). Install Maven 3.8+ or set MVN=/path/to/mvn." >&2
  echo "       See README.md section 3 (Installation)." >&2
  exit 2
fi
if ! command -v java >/dev/null 2>&1; then
  echo "error: java not found. Install JDK 17+ and put its bin/ on PATH (export JAVA_HOME=...)." >&2
  echo "       See README.md section 3 (Installation)." >&2
  exit 2
fi

JAVA_MAJOR="$(java -version 2>&1 | awk -F'"' '/version/ {print $2}' | cut -d. -f1)"
if [ "${JAVA_MAJOR:-0}" -lt 17 ] 2>/dev/null; then
  echo "error: JDK 17+ required, found ${JAVA_MAJOR:-unknown}. Set JAVA_HOME/PATH to a JDK 17+." >&2
  exit 2
fi

"${MVN}" -q -DskipTests package dependency:build-classpath \
  -Dmdep.outputFile=target/classpath.txt

exec java -cp "target/classes:$(cat target/classpath.txt)" \
  "com.dobot.quad.examples.${MAIN}" "$@"
