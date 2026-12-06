# Receta de GameNetworkingSockets

Se conserva la receta del baseline de vcpkg
`0e54c56a29db185d784a3afeb864b8ca822c1866` y la versión estable GNS 1.6.1.
La única modificación funcional es pasar `Protobuf_USE_STATIC_LIBS` según el tipo de enlace
del triplet. Sin esa opción, GNS define `PROTOBUF_USE_DLLS` al compilar con MSVC incluso
cuando Protobuf se construye estáticamente, y el enlace busca símbolos `__imp_` inexistentes.

El puerto local tiene revisión 1 para distinguir su caché binaria de la receta original.
No se modifica código fuente de GNS, Protobuf ni el resto de dependencias. La licencia MIT
de la receta original de vcpkg se conserva en `LICENSE.txt`.
