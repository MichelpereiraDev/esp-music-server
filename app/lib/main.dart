import 'dart:io' show Platform;
import 'package:flutter/material.dart';
import 'package:just_audio_background/just_audio_background.dart';
import 'package:just_audio_media_kit/just_audio_media_kit.dart';
import 'app_scope.dart';
import 'controllers/library_controller.dart';
import 'controllers/player_controller.dart';
import 'controllers/playlist_controller.dart';
import 'controllers/session_controller.dart';
import 'services/api_service.dart';
import 'theme.dart';
import 'views/home_view.dart';
import 'views/login_view.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  if (Platform.isLinux || Platform.isWindows) {
    // Desktop: o just_audio precisa do media_kit (libmpv) como backend.
    JustAudioMediaKit.ensureInitialized(linux: true, windows: true);
  } else {
    // Android/iOS: reprodução em segundo plano com notificação.
    await JustAudioBackground.init(
      androidNotificationChannelId: 'com.espmusic.channel.audio',
      androidNotificationChannelName: 'ESP Music',
      androidNotificationOngoing: true,
    );
  }
  final api = ApiService();
  final session = SessionController(api);
  await session.loadSaved();
  final playlists = PlaylistController();
  await playlists.load();
  runApp(MusicApp(
    session: session,
    library: LibraryController(api),
    player: PlayerController(api),
    playlists: playlists,
  ));
}

class MusicApp extends StatelessWidget {
  const MusicApp({
    super.key,
    required this.session,
    required this.library,
    required this.player,
    required this.playlists,
  });

  final SessionController session;
  final LibraryController library;
  final PlayerController player;
  final PlaylistController playlists;

  @override
  Widget build(BuildContext context) {
    return AppScope(
      session: session,
      library: library,
      player: player,
      playlists: playlists,
      child: MaterialApp(
        title: 'ESP Music',
        debugShowCheckedModeBanner: false,
        theme: buildTheme(),
        home: ListenableBuilder(
          listenable: session,
          builder: (context, _) =>
              session.connected ? const HomeView() : const LoginView(),
        ),
      ),
    );
  }
}
