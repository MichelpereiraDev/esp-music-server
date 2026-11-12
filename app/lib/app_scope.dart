import 'package:flutter/widgets.dart';
import 'controllers/library_controller.dart';
import 'controllers/player_controller.dart';
import 'controllers/playlist_controller.dart';
import 'controllers/session_controller.dart';

/// Entrega os controllers para qualquer tela.
class AppScope extends InheritedWidget {
  const AppScope({
    super.key,
    required this.session,
    required this.library,
    required this.player,
    required this.playlists,
    required super.child,
  });

  final SessionController session;
  final LibraryController library;
  final PlayerController player;
  final PlaylistController playlists;

  static AppScope of(BuildContext context) =>
      context.getInheritedWidgetOfExactType<AppScope>()!;

  @override
  bool updateShouldNotify(AppScope oldWidget) => false;
}
