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

"${MVN}" -q -DskipTests package dependency:build-classpath \
  -Dmdep.outputFile=target/classpath.txt

exec java -cp "target/classes:$(cat target/classpath.txt)" \
  "com.dobot.quad.examples.${MAIN}" "$@"
