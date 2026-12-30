# Security policy

## Supported code

Security fixes target the latest commit on the main branch. The repository
contains educational C++ examples, build scripts and tests.

## Reporting a vulnerability

[Send a private vulnerability report](https://github.com/aliaksei-ivanou-by/cpp-practice/security/advisories/new).
Keep sensitive details out of public issues, pull requests and CI logs.
Include the commit, target name, operating system, compiler, dependency versions,
observed impact and a minimal example using synthetic data. Remove credentials,
private URLs and personal information before sending logs.

## Running the examples safely

- Use the local HTTP test fixture to try the downloader. For remote benchmarks,
  provide a trusted HTTPS endpoint you have permission to use. The full benchmark
  makes 400 requests and can run 50 concurrently. Never put secrets in URLs.
- Run the shared memory demo with two trusted processes on the same machine.
  Its fixed resource names are for a single pair. Do not send sensitive data.
- Run large benchmarks on a machine with sufficient spare memory and CPU time.

## Maintenance

Review dependency and workflow changes before merging. Keep Actions pinned to
commit hashes. Run the Windows and Linux test suites, including the Linux
sanitizer build. See the [build instructions](README.md#build-and-test).
