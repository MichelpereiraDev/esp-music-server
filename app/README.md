# App Flutter — ESP Music

Player para o [ESP Music Server](../README.md). Arquitetura **MVC** (modelos, controladores com `ChangeNotifier`, views e widgets), sem pacotes de gerenciamento de estado. Roda em **Android, Linux e Windows**.

```bash
bash setup.sh        # Linux/macOS: gera android/ (e linux/), aplica manifest e ícone, baixa dependências
.\setup.ps1          # Windows: gera windows/, aplica o ícone, baixa dependências

flutter run                       # Android com depuração USB
flutter run -d linux              # ou: flutter run -d windows
flutter build apk --release       # Android
flutter build linux --release     # Linux
flutter build windows --release   # Windows
```

> **Não rode `flutter clean` entre o `build` e o `install`**: ele apaga o APK recém-gerado.

Empacotamento (`.deb`, instalador do Windows) e releases: [`docs/BUILD.md`](../docs/BUILD.md). Detalhes do MVC: [`docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md).
