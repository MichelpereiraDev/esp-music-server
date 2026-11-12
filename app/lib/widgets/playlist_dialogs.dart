import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../models/track.dart';
import '../theme.dart';

Future<String?> promptText(BuildContext context,
    {required String title, String initial = '', String hint = 'Nome'}) {
  final ctrl = TextEditingController(text: initial);
  return showDialog<String>(
    context: context,
    builder: (ctx) => AlertDialog(
      title: Text(title),
      content: TextField(
        controller: ctrl,
        autofocus: true,
        decoration: InputDecoration(hintText: hint),
        onSubmitted: (v) => Navigator.pop(ctx, v),
      ),
      actions: [
        TextButton(
            onPressed: () => Navigator.pop(ctx), child: const Text('Cancelar')),
        FilledButton(
            onPressed: () => Navigator.pop(ctx, ctrl.text),
            child: const Text('OK')),
      ],
    ),
  );
}

void showAddToPlaylistSheet(BuildContext context, Track track) {
  final scope = AppScope.of(context);
  final messenger = ScaffoldMessenger.of(context);
  showModalBottomSheet<void>(
    context: context,
    backgroundColor: AppColors.surfaceHigh,
    builder: (ctx) => SafeArea(
      child: ListenableBuilder(
        listenable: scope.playlists,
        builder: (_, __) => ListView(
          shrinkWrap: true,
          children: [
            ListTile(
              leading: const Icon(Icons.add),
              title: const Text('Nova playlist...'),
              onTap: () async {
                Navigator.pop(ctx);
                final name = await promptText(context, title: 'Nova playlist');
                if (name == null) return;
                final pl = scope.playlists.create(name);
                scope.playlists.addTrack(pl, track);
                messenger.showSnackBar(
                    SnackBar(content: Text('Adicionada a "${pl.name}"')));
              },
            ),
            for (final pl in scope.playlists.playlists)
              ListTile(
                leading: const Icon(Icons.queue_music),
                title: Text(pl.name),
                subtitle: Text('${pl.paths.length} faixas',
                    style: const TextStyle(color: AppColors.textDim)),
                onTap: () {
                  Navigator.pop(ctx);
                  final added = scope.playlists.addTrack(pl, track);
                  messenger.showSnackBar(SnackBar(
                      content: Text(added
                          ? 'Adicionada a "${pl.name}"'
                          : 'Já está em "${pl.name}"')));
                },
              ),
          ],
        ),
      ),
    ),
  );
}
