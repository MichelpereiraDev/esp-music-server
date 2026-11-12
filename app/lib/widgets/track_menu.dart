import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../models/track.dart';
import '../theme.dart';
import 'playlist_dialogs.dart';

/// Menu ⋮ da faixa: tocar a seguir, adicionar à fila, adicionar à playlist.
class TrackMenu extends StatelessWidget {
  const TrackMenu({super.key, required this.track});
  final Track track;

  @override
  Widget build(BuildContext context) {
    return PopupMenuButton<String>(
      icon: const Icon(Icons.more_vert, color: AppColors.textDim),
      color: AppColors.surfaceHigh,
      onSelected: (v) {
        final player = AppScope.of(context).player;
        final messenger = ScaffoldMessenger.of(context);
        switch (v) {
          case 'next':
            player.playNext(track);
            messenger.showSnackBar(
                const SnackBar(content: Text('Toca a seguir')));
          case 'queue':
            player.addToQueue(track);
            messenger.showSnackBar(
                const SnackBar(content: Text('Adicionada à fila')));
          case 'playlist':
            showAddToPlaylistSheet(context, track);
        }
      },
      itemBuilder: (_) => const [
        PopupMenuItem(value: 'next', child: Text('Tocar a seguir')),
        PopupMenuItem(value: 'queue', child: Text('Adicionar à fila')),
        PopupMenuItem(value: 'playlist', child: Text('Adicionar à playlist')),
      ],
    );
  }
}
