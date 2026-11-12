import 'dart:math';
import 'package:flutter/foundation.dart';
import 'package:just_audio/just_audio.dart';
import 'package:just_audio_background/just_audio_background.dart';
import '../models/track.dart';
import '../services/api_service.dart';

/// Reprodução com fila de verdade (ConcatenatingAudioSource) e notificação
/// com controles (just_audio_background). Toca com a tela desligada.
class PlayerController extends ChangeNotifier {
  PlayerController(this.api) {
    _player.currentIndexStream.listen((i) {
      index = i ?? -1;
      notifyListeners();
    });
    _player.playingStream.listen((_) => notifyListeners());
    _player.shuffleModeEnabledStream.listen((v) {
      shuffle = v;
      notifyListeners();
    });
    _player.loopModeStream.listen((m) {
      repeat = m;
      notifyListeners();
    });
    _player.playbackEventStream.listen((_) {}, onError: (Object e, StackTrace _) {
      error = 'Erro ao tocar: $e';
      notifyListeners();
    });
  }

  final ApiService api;
  final AudioPlayer _player = AudioPlayer();
  ConcatenatingAudioSource? _playlist;

  /// Fila atual (mesma ordem do player)
  List<Track> queue = [];
  int index = -1;
  bool shuffle = false;
  LoopMode repeat = LoopMode.off;
  double volume = 1.0;
  String? error;

  Track? get current =>
      (index >= 0 && index < queue.length) ? queue[index] : null;
  bool get playing => _player.playing;
  Duration? get duration => _player.duration;
  Stream<Duration> get positionStream => _player.positionStream;
  Stream<Duration?> get durationStream => _player.durationStream;

  AudioSource _source(Track t) => AudioSource.uri(
        api.streamUri(t),
        headers: api.headers,
        tag: MediaItem(
          id: t.path,
          title: t.title,
          album: t.album,
          artUri: api.coverUri(t),
        ),
      );

  // ── Tocar ──
  Future<void> playQueue(List<Track> q, int i, {bool shuffleOn = false}) async {
    if (q.isEmpty) return;
    queue = List<Track>.of(q);
    final src = ConcatenatingAudioSource(children: queue.map(_source).toList());
    _playlist = src;
    error = null;
    index = i;
    notifyListeners();
    try {
      await _player.setAudioSource(src,
          initialIndex: i, initialPosition: Duration.zero);
      if (shuffleOn) {
        await _player.setShuffleModeEnabled(true);
        await _player.shuffle();
      }
      _player.play(); // sem await: só completa quando a reprodução para
    } catch (e) {
      error = 'Erro ao tocar: $e';
      notifyListeners();
    }
  }

  Future<void> playShuffled(List<Track> q) =>
      playQueue(q, q.isEmpty ? 0 : Random().nextInt(q.length), shuffleOn: true);

  // ── Fila ──
  Future<void> playNext(Track t) async {
    if (_playlist == null || queue.isEmpty) return playQueue([t], 0);
    final at = (index < 0 ? 0 : index) + 1;
    await _playlist!.insert(at, _source(t));
    queue.insert(at, t);
    notifyListeners();
  }

  Future<void> addToQueue(Track t) async {
    if (_playlist == null || queue.isEmpty) return playQueue([t], 0);
    await _playlist!.add(_source(t));
    queue.add(t);
    notifyListeners();
  }

  Future<void> removeFromQueue(int i) async {
    if (_playlist == null || i < 0 || i >= queue.length) return;
    if (queue.length == 1) return stop();
    await _playlist!.removeAt(i);
    queue.removeAt(i);
    notifyListeners();
  }

  Future<void> moveInQueue(int from, int to) async {
    if (_playlist == null || from == to) return;
    await _playlist!.move(from, to);
    final t = queue.removeAt(from);
    queue.insert(to, t);
    notifyListeners();
  }

  Future<void> jumpTo(int i) async {
    if (i < 0 || i >= queue.length) return;
    await _player.seek(Duration.zero, index: i);
    _player.play();
  }

  // ── Controles ──
  Future<void> next() => _player.seekToNext();

  Future<void> previous() async {
    if (_player.position > const Duration(seconds: 3)) {
      await _player.seek(Duration.zero);
    } else {
      await _player.seekToPrevious();
    }
  }

  Future<void> togglePlay() async {
    if (current == null) return;
    if (_player.playing) {
      await _player.pause();
    } else {
      if (_player.processingState == ProcessingState.completed) {
        await _player.seek(Duration.zero, index: 0);
      }
      _player.play();
    }
  }

  Future<void> seek(Duration d) => _player.seek(d);

  Future<void> toggleShuffle() async {
    final on = !_player.shuffleModeEnabled;
    await _player.setShuffleModeEnabled(on);
    if (on) await _player.shuffle();
  }

  Future<void> cycleRepeat() {
    final next = switch (_player.loopMode) {
      LoopMode.off => LoopMode.all,
      LoopMode.all => LoopMode.one,
      LoopMode.one => LoopMode.off,
    };
    return _player.setLoopMode(next);
  }

  void setVolume(double v) {
    volume = v;
    _player.setVolume(v);
    notifyListeners();
  }

  Future<void> stop() async {
    await _player.stop();
    queue = [];
    index = -1;
    _playlist = null;
    notifyListeners();
  }

  @override
  void dispose() {
    _player.dispose();
    super.dispose();
  }
}
