# Web management security audit

**Reviewed:** 2026-12-07  
**Implementation branch:** fix/http-parser-hardening  
**Status:** Containment and HTTP parser hardening pass the current x86_64 and aarch64 CI security-test gate (run #47926020805). This is not a complete remote-management security solution; release blockers remain.

## Confirmed findings

| ID | Severity | Finding | Evidence |
|---|---|---|---|
| WEB-001 | Critical | Management API has no authentication enforcement. | WebInterface request routing contains no check of enable_authentication, auth_username, auth_password, Authorization, or session credentials. |
| WEB-002 | Critical | Management server binds to all IPv4 interfaces. | setup_server() sets sin_addr.s_addr to INADDR_ANY. |
| WEB-003 | High | Wildcard CORS is enabled by default. | HTTPResponse adds Access-Control-Allow-Origin: * and WebInterface::add_cors_headers() emits wildcard origins. |
| WEB-004 | High | HTTP parser corrupts the request method and does not reliably read request bodies. | Request-line parser extracts the third token into request.method; handle_connection() stops reading after headers, while config POST expects a body. |
| WEB-005 | High | Request size and socket read time are not bounded. | The original connection handler reads into an unbounded std::string and has no receive timeout. |
| WEB-006 | Medium | URL percent-decoding can use an uninitialized integer for malformed escapes. | url_decode() did not check hexadecimal conversion before using the value. |
| WEB-007 | High | No TLS is implemented by this embedded HTTP server. | The server accepts plain TCP HTTP connections. |

## Remediation in this branch

- Bind the management listener to 127.0.0.1 only. LAN access remains disabled until authentication and TLS are implemented and tested.
- Fail closed if enable_authentication is set, because the advertised authentication feature is not implemented.
- Remove built-in admin/admin credentials and set authentication credentials empty by default.
- Remove wildcard CORS headers; same-origin localhost UI does not need CORS.
- Parse HTTP/1.0 and HTTP/1.1 request lines correctly.
- Read the complete Content-Length body with strict 1 MiB body and 16 KiB header limits; reject duplicate/invalid lengths and unsupported transfer encodings.
- Apply socket read/write timeouts and handle partial writes.
- Validate URL percent-escape sequences.
- Add an automated integration test for correct method/body parsing, loopback-only binding, absent wildcard CORS, empty default credentials, fail-closed authentication configuration, oversized body rejection, duplicate Content-Length rejection, and unsupported chunked encoding.

## Remaining release requirements

This branch is a containment patch, not a complete remote-management security solution.

1. Implement real authentication with password hashing, safe credential provisioning, and session/token handling.
2. Add TLS or document a supported authenticated TLS reverse-proxy deployment.
3. Add CSRF protection and a strict CORS origin allowlist if cross-origin access is ever required.
4. Replace hand-written JSON substring parsing with a proper JSON parser and strict field validation.
5. Add further tests for malformed URL escapes, socket timeout behavior, partial writes, and malformed request lines.
6. Perform a separate security review before allowing LAN or Internet exposure.

**Deployment rule:** Until those requirements are met, do not expose port 8080 to a LAN, public network, or untrusted container. Loopback-only binding reduces network exposure but is not a complete security boundary against malicious browser pages, local processes, or DNS-rebinding/CSRF techniques. Keep the service stopped when not needed and use it only in a trusted local environment.
