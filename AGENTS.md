# VIMP contributor instructions

- Source code and identifiers are English. Development reports and documentation are Spanish.
- Keep the server authoritative and dependencies acyclic.
- Use C++23, RAII, explicit wire serialization, bounded inputs and steady clocks.
- Keep the application event loop on one thread; only the network library owns background threads.
- Never add proprietary game files, leaked code or unofficial game ports.
- Do not implement future modules with stubs that pretend to work.
- Update protocol documentation when modifying wire rules.
- Build and run CTest after meaningful code changes. Report actual results and limitations.
- Never commit build trees, dependencies, secrets or generated logs.
