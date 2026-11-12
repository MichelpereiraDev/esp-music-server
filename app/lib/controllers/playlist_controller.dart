import 'dart:convert';
import 'package:flutter/foundation.dart';
import 'package:shared_preferences/shared_preferences.dart';
import '../models/playlist.dart';
import '../models/track.dart';

/// Playlists salvas no celular (SharedPreferences).
class PlaylistController extends ChangeNotifier {
  static const _key = 'playlists_v1';

  List<Playlist> playlists = [];

  Future<void> load() async {
    try {
      final p = await SharedPreferences.getInstance();
      final raw = p.getString(_key);
      if (raw != null) {
        playlists = (jsonDecode(raw) as List)
            .map((e) => Playlist.fromJson(e as Map<String, dynamic>))
            .toList();
      }
    } catch (_) {}
    notifyListeners();
  }

  Future<void> _save() async {
    try {
      final p = await SharedPreferences.getInstance();
      await p.setString(
          _key, jsonEncode(playlists.map((e) => e.toJson()).toList()));
    } catch (_) {}
  }

  Playlist create(String name) {
    final pl = Playlist(name: name.trim().isEmpty ? 'Nova playlist' : name.trim());
    playlists.add(pl);
    _save();
    notifyListeners();
    return pl;
  }

  void rename(Playlist p, String name) {
    if (name.trim().isEmpty) return;
    p.name = name.trim();
    _save();
    notifyListeners();
  }

  void delete(Playlist p) {
    playlists.remove(p);
    _save();
    notifyListeners();
  }

  /// Retorna false se a faixa já estava na playlist.
  bool addTrack(Playlist p, Track t) {
    if (p.paths.contains(t.path)) return false;
    p.paths.add(t.path);
    _save();
    notifyListeners();
    return true;
  }

  void removeTrack(Playlist p, String path) {
    p.paths.remove(path);
    _save();
    notifyListeners();
  }

  /// Converte os caminhos salvos em faixas da biblioteca (ignora as que sumiram).
  List<Track> tracksOf(Playlist p, List<Track> library) {
    final map = {for (final t in library) t.path: t};
    return [
      for (final path in p.paths)
        if (map[path] != null) map[path]!
    ];
  }
}
