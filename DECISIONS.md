# libopenfigi — décisions

Bibliothèque partagée de l'API OpenFIGI v3 pour Haiku, tirée de Financial
(`src/net/OpenFigi.cpp`, `src/support/Isin.cpp`) le 2026-12-24.

| Date | Décision | Raison |
|---|---|---|
| 2026-12-24 | Dépôt `ultrariri/libopenfigi` (privé), cloné dans `libopenfigi/` de l'atelier `haiku-dev`. | Choix du propriétaire : bibliothèque autonome, publiée en `.hpkg` et documentée pour d'autres développeurs. |
| 2026-12-24 | Licence MIT. | Choix du propriétaire. |
| 2026-12-24 | Bibliothèque partagée `libopenfigi.so`, soname `libopenfigi.so.0` (0 tant que l'interface peut changer, 1 à la version 1.0). Interface binaire stable par « pimpl » : chaque classe publique ne contient qu'un pointeur vers ses données. Seuls les symboles marqués `OPENFIGI_EXPORT` sont exportés (`-fvisibility=hidden`). | Choix du propriétaire (bibliothèque partagée) ; seul utilisateur pour l'instant : Financial. |
| 2026-12-24 | Bibliothèques du système uniquement : `netservices2` (`BHttpSession`, en-têtes privés, `libnetservices2.a`), `BJson` et `BJsonTextWriter` (`libshared.a`), `libbnetapi`, `libbe`. Pas de libcurl. Les bibliothèques statiques sont incluses dans `libopenfigi.so` : les applications n'ont pas besoin des en-têtes privés. | Choix du propriétaire : utiliser au maximum les bibliothèques du système. En-têtes de `netservices2` inchangés depuis octobre 2022 (R1/beta4) selon l'historique de Haiku ; API privées, sans garantie. |
| 2026-12-24 | La bibliothèque fonctionne avec et sans clé d'API ; la clé est donnée par l'application (`Client::SetApiKey()`), gardée en mémoire seulement. | Choix du propriétaire. |
| 2026-12-24 | Un objet `Client` porte la clé et le délai (plus de variable globale) ; utilisable par plusieurs threads. | Accord du propriétaire. |
| 2026-12-24 | Codes d'erreur (`status_t` : erreurs Haiku et `OpenFigi::kError…`), jamais de texte traduit ; `ErrorDetails` donne le statut HTTP, le délai `retry-after` et le texte d'OpenFIGI. Pas d'exception à travers l'interface. | Choix du propriétaire ; convention de Haiku. |
| 2026-12-24 | Les filtres de l'API sont repris tels quels (`Filter`), ainsi que la pagination (`next` / `start`), le mapping de plusieurs identifiants par requête, `/v3/filter` et `/v3/mapping/values`. Le tri et le filtrage propres à une application (Paris en premier dans Financial) restent dans l'application. | Choix du propriétaire : la lib reprend le fonctionnement de l'API. |
| 2026-12-24 | Validation des ISIN (`openfigi/Isin.h`) intégrée à la bibliothèque. | Choix du propriétaire. |
| 2026-12-24 | Une seule `BHttpSession` pour tout le programme, jamais détruite (bogue HAIKU-BUG-0004 de `haiku-dev/haiku-bugs`). | Contournement d'un bogue de Haiku R1/beta6. |
| 2026-12-24 | Paquets `libopenfigi` et `libopenfigi_devel` (`_x86` sur x86_gcc2), version 0.1.0-1, licence « MIT » du système ; diffusion sur le dépôt `fevik` uniquement, HaikuPorts plus tard. | Choix du propriétaire. |
| 2026-12-24 | Documentation pour les développeurs en anglais (`README.md`, commentaires des en-têtes). | Langue de Haiku et de HaikuPorts. |
| 2026-12-24 | Titulaire des droits : « Thierry Leroux (ultrabill) », adresse `dev@ultrabill.net`. En-tête des sources : « Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>. » ; même titulaire dans `LICENSE` (MIT) et dans `copyrights` des deux `PackageInfo`. `packager` des deux `PackageInfo` : « Thierry Leroux <dev@ultrabill.net> ». Le vendor reste « ultrabill ». | Choix du propriétaire : nom réel et pseudo, comme beaucoup de contributions à Haiku. |

## Points en attente
- Intégration à HaikuPorts : plus tard, sur décision du propriétaire.
