import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../theme.dart';

class MoreView extends StatelessWidget {
  const MoreView({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final lib = scope.library;
    return SafeArea(
      bottom: false,
      child: ListenableBuilder(
        listenable: lib,
        builder: (context, _) {
          return ListView(
            children: [
              const Padding(
                padding: EdgeInsets.fromLTRB(20, 16, 20, 8),
                child: Text('Mais',
                    style:
                        TextStyle(fontSize: 28, fontWeight: FontWeight.bold)),
              ),
              ListTile(
                leading: const Icon(Icons.wifi),
                title: const Text('Servidor'),
                subtitle: Text(scope.session.api.ip,
                    style: const TextStyle(color: AppColors.textDim)),
              ),
              ListTile(
                leading: const Icon(Icons.library_music_outlined),
                title: const Text('Biblioteca'),
                subtitle: Text(
                    '${lib.tracks.length} músicas · ${lib.albums.length} álbuns',
                    style: const TextStyle(color: AppColors.textDim)),
              ),
              ListTile(
                leading: const Icon(Icons.refresh),
                title: const Text('Recarregar biblioteca'),
                onTap: lib.load,
              ),
              const Divider(),
              ListTile(
                leading: const Icon(Icons.logout),
                title: const Text('Sair'),
                onTap: () async {
                  await scope.player.stop();
                  scope.session.disconnect();
                },
              ),
            ],
          );
        },
      ),
    );
  }
}
