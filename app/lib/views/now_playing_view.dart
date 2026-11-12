import 'package:flutter/material.dart';
import 'package:just_audio/just_audio.dart' show LoopMode;
import '../app_scope.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';
import '../widgets/seek_bar.dart';
import 'queue_view.dart';

void openNowPlaying(BuildContext context) {
  Navigator.of(context).push(MaterialPageRoute(
    fullscreenDialog: true,
    builder: (_) => const NowPlayingView(),
  ));
}

class NowPlayingView extends StatelessWidget {
  const NowPlayingView({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final player = scope.player;
    return ListenableBuilder(
      listenable: player,
      builder: (context, _) {
        final t = player.current;
        return Scaffold(
          appBar: AppBar(
            leading: IconButton(
              icon: const Icon(Icons.keyboard_arrow_down, size: 32),
              onPressed: () => Navigator.of(context).pop(),
            ),
            title: const Text('Tocando agora',
                style: TextStyle(fontSize: 15, color: AppColors.textDim)),
            centerTitle: true,
            actions: [
              IconButton(
                icon: const Icon(Icons.queue_music),
                tooltip: 'Fila',
                onPressed: () => Navigator.of(context).push(
                    MaterialPageRoute(builder: (_) => const QueueView())),
              ),
            ],
          ),
          body: t == null
              ? const Center(child: Text('Nada tocando'))
              : SafeArea(
                  child: Column(
                    children: [
                      Expanded(
                        child: Padding(
                          padding: const EdgeInsets.fromLTRB(32, 8, 32, 16),
                          child: Center(
                            child: AspectRatio(
                              aspectRatio: 1,
                              child: CoverArt(
                                  seed: t.album,
                                  radius: 14,
                                  cacheWidth: 900,
                                  imageUrl: scope.session.api.coverUrl(t)),
                            ),
                          ),
                        ),
                      ),
                      Padding(
                        padding: const EdgeInsets.symmetric(horizontal: 24),
                        child: Column(
                          children: [
                            Text(t.title,
                                textAlign: TextAlign.center,
                                maxLines: 2,
                                overflow: TextOverflow.ellipsis,
                                style: const TextStyle(
                                    fontSize: 20, fontWeight: FontWeight.w600)),
                            const SizedBox(height: 6),
                            Text(t.album,
                                maxLines: 1,
                                overflow: TextOverflow.ellipsis,
                                style: const TextStyle(
                                    color: AppColors.textDim, fontSize: 14)),
                            const SizedBox(height: 4),
                            Text('${t.format} · ${t.size}',
                                style: const TextStyle(
                                    color: AppColors.accent, fontSize: 12)),
                            if (player.error != null) ...[
                              const SizedBox(height: 6),
                              Text(player.error!,
                                  textAlign: TextAlign.center,
                                  style: const TextStyle(
                                      color: Colors.redAccent, fontSize: 12)),
                            ],
                          ],
                        ),
                      ),
                      const SizedBox(height: 8),
                      SeekBar(player: player),
                      Row(
                        mainAxisAlignment: MainAxisAlignment.spaceEvenly,
                        children: [
                          IconButton(
                            icon: const Icon(Icons.shuffle),
                            color: player.shuffle
                                ? AppColors.accent
                                : AppColors.textDim,
                            onPressed: player.toggleShuffle,
                          ),
                          IconButton(
                            iconSize: 40,
                            icon: const Icon(Icons.skip_previous_rounded),
                            onPressed: player.previous,
                          ),
                          IconButton.filled(
                            iconSize: 40,
                            style: IconButton.styleFrom(
                              backgroundColor: Colors.white,
                              foregroundColor: Colors.black,
                              fixedSize: const Size(72, 72),
                            ),
                            icon: Icon(player.playing
                                ? Icons.pause_rounded
                                : Icons.play_arrow_rounded),
                            onPressed: player.togglePlay,
                          ),
                          IconButton(
                            iconSize: 40,
                            icon: const Icon(Icons.skip_next_rounded),
                            onPressed: () => player.next(),
                          ),
                          IconButton(
                            icon: Icon(player.repeat == LoopMode.one
                                ? Icons.repeat_one
                                : Icons.repeat),
                            color: player.repeat == LoopMode.off
                                ? AppColors.textDim
                                : AppColors.accent,
                            onPressed: player.cycleRepeat,
                          ),
                        ],
                      ),
                      Padding(
                        padding: const EdgeInsets.fromLTRB(24, 8, 24, 16),
                        child: Row(
                          children: [
                            const Icon(Icons.volume_down,
                                color: AppColors.textDim),
                            Expanded(
                              child: Slider(
                                value: player.volume,
                                onChanged: player.setVolume,
                              ),
                            ),
                            const Icon(Icons.volume_up,
                                color: AppColors.textDim),
                          ],
                        ),
                      ),
                    ],
                  ),
                ),
        );
      },
    );
  }
}
