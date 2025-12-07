import { useState, useEffect, useRef } from 'react';
import MicrophoneSvg from './MicrophoneSvg';

enum SessionState {
  Unknown = 'unknown',
  Ready = 'ready',
  Loading = 'loading',
  Active = 'active',
  Error = 'error',
}

interface SessionProps {
  stream: MediaStream | null;
  size: number;
  padding?: number;
  style?: React.CSSProperties;
}

export default function Session({ stream, size, padding = 8, style }: SessionProps) {
  const [volume, setVolume] = useState(0);
  const [isHovered, setIsHovered] = useState(false);
  const [sessionState, setSessionState] = useState<SessionState>(SessionState.Unknown);
  const audioContextRef = useRef<AudioContext | null>(null);
  const analyserRef = useRef<AnalyserNode | null>(null);
  const animationFrameRef = useRef<number | null>(null);
  const peerConnectionRef = useRef<RTCPeerConnection | null>(null);
  const [sessionId, setSessionId] = useState<string | null>(null);
  const [transcriptions, setTranscriptions] = useState<{text: string}[]>([]);

  useEffect(() => {
    const sessionEventSource = new EventSource('/api/sessions')
      sessionEventSource.addEventListener('id', (event) => {
          setSessionId(JSON.parse(event.data));
          setSessionState(SessionState.Ready);
      });
      sessionEventSource.addEventListener('transcription', (event) => {
        setTranscriptions(prevTranscriptions => [...prevTranscriptions, JSON.parse(event.data)]);
      });
      sessionEventSource.onerror = (event) => {
        console.error('error creating session:', event);
        setSessionState(SessionState.Error);
      }
  }, []);

  useEffect(() => {
    // Cleanup previous audio context
    if (audioContextRef.current) {
      audioContextRef.current.close();
      audioContextRef.current = null;
    }
    if (animationFrameRef.current) {
      cancelAnimationFrame(animationFrameRef.current);
      animationFrameRef.current = null;
    }
    setVolume(0);

    if (!stream) return;

    // Create audio context and analyser
    const audioContext = new AudioContext();
    const analyser = audioContext.createAnalyser();
    analyser.fftSize = 256;
    analyser.smoothingTimeConstant = 0.8;

    const source = audioContext.createMediaStreamSource(stream);
    source.connect(analyser);

    audioContextRef.current = audioContext;
    analyserRef.current = analyser;

    // Continuously read volume
    const dataArray = new Uint8Array(analyser.frequencyBinCount);
    
    const updateVolume = () => {
      if (!analyserRef.current) return;

      analyserRef.current.getByteFrequencyData(dataArray);
      
      // Calculate average volume
      const average = dataArray.reduce((sum, value) => sum + value, 0) / dataArray.length;
      const normalizedVolume = average / 255; // Normalize to 0-1
      
      setVolume(normalizedVolume);
      animationFrameRef.current = requestAnimationFrame(updateVolume);
    };

    updateVolume();

    // Cleanup on unmount or stream change
    return () => {
      if (audioContextRef.current) {
        audioContextRef.current.close();
        audioContextRef.current = null;
      }
      if (animationFrameRef.current) {
        cancelAnimationFrame(animationFrameRef.current);
        animationFrameRef.current = null;
      }
    };
  }, [stream]);

  if (!stream) return null;

  const checkAndTransitionToActive = (peerConnection: RTCPeerConnection) => {
    const signalingOk = peerConnection.signalingState === 'stable';
    const iceOk = peerConnection.iceConnectionState === 'connected' || peerConnection.iceConnectionState === 'completed';
    if (signalingOk && iceOk) {
      setSessionState(SessionState.Active);
    }
  };

  const onClick = () => {
    if (!stream || !sessionId || sessionState !== SessionState.Ready) return;

    setSessionState(SessionState.Loading);

    const peerConnection = new RTCPeerConnection();
    peerConnectionRef.current = peerConnection;

    stream.getTracks().forEach(track => {
      peerConnection.addTrack(track, stream);
    });
    peerConnection.onicecandidate = (event) => {
      if (event.candidate) {
        fetch(`/api/sessions/${sessionId}/ice-candidate`, {
          method: 'POST',
          headers: {
            'Content-Type': 'application/json',
          },
          body: JSON.stringify(event.candidate.toJSON()),
        });
      }
    }
    peerConnection.oniceconnectionstatechange = () => {
      console.log('ice connection state changed:', peerConnection.iceConnectionState);
      checkAndTransitionToActive(peerConnection);
    }
    peerConnection.onicegatheringstatechange = () => {
      console.log('ice gathering state changed:', peerConnection.iceGatheringState);
    }
    peerConnection.onconnectionstatechange = () => {
      console.log('connection state changed:', peerConnection.connectionState);
    }
    peerConnection.ontrack = (event) => {
      console.log('track added:', event.track);
    }
    peerConnection.onicecandidateerror = (event) => {
      console.error('ice candidate error:', event.errorText);
    }
    peerConnection.onsignalingstatechange = () => {
      console.log('signaling state changed:', peerConnection.signalingState);
      checkAndTransitionToActive(peerConnection);
    }
    peerConnection.createOffer().then(offer => {
      peerConnection.setLocalDescription(offer);
      fetch(`/api/sessions/${sessionId}/sdp`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify({ sdp: offer.sdp }),
      })
        .then(res => res.json())
        .then(({sdp}: {sdp: string}) => {
          peerConnection.setRemoteDescription(new RTCSessionDescription({ type: 'answer', sdp }));
        })
        .catch(err => {
          console.error('error sending sdp:', err);
        });
    });
  };

  const spinnerSize = size + 8;
  const strokeWidth = 3;
  const radius = (spinnerSize - strokeWidth) / 2;
  const circumference = 2 * Math.PI * radius;

  return (
    <div style={{ display: 'flex', flexDirection: 'column', alignItems: 'center' }}>
      <div style={{ position: 'relative', ...style }}>
        {sessionState === SessionState.Loading && (
          <svg
            width={spinnerSize}
            height={spinnerSize}
            style={{
              position: 'absolute',
              top: '50%',
              left: '50%',
              transform: 'translate(-50%, -50%)',
              zIndex: 2,
            }}
          >
            <style>
              {`
                @keyframes spin {
                  0% { transform: rotate(0deg); }
                  100% { transform: rotate(360deg); }
                }
              `}
            </style>
            <circle
              cx={spinnerSize / 2}
              cy={spinnerSize / 2}
              r={radius}
              fill="none"
              stroke="#4caf50"
              strokeWidth={strokeWidth}
              strokeDasharray={`${circumference * 0.25} ${circumference * 0.75}`}
              strokeLinecap="round"
              style={{
                transformOrigin: 'center',
                animation: 'spin 1s linear infinite',
              }}
            />
          </svg>
        )}
        <div 
          onClick={onClick}
          onMouseEnter={() => setIsHovered(true)}
          onMouseLeave={() => setIsHovered(false)}
          style={{ 
            width: `${size}px`, 
            height: `${size}px`,
            position: 'relative',
            padding: `${padding}px`,
            borderRadius: '50%',
            backgroundColor: sessionState === SessionState.Error ? '#f44336' : '#ffffff',
            boxShadow: sessionState === SessionState.Active
              ? '0 0 12px rgba(76, 175, 80, 0.8)'
              : isHovered ? '0 0 12px rgba(0, 0, 0, 0.5)' : '0 0 12px rgba(0, 0, 0, 0.25)',
            boxSizing: 'border-box',
            overflow: 'hidden',
            cursor: sessionState === SessionState.Ready ? 'pointer' : 'default',
            transition: 'box-shadow 0.15s ease-out, background-color 0.15s ease-out',
          }}>
          <div style={{
            position: 'absolute',
            bottom: padding,
            left: padding,
            right: padding,
            height: `calc(${volume * 100}% - ${padding * 2}px)`,
            maxHeight: `calc(100% - ${padding * 2}px)`,
            backgroundColor: volume > 0.7 ? '#f44336' : volume > 0.4 ? '#ff9800' : '#4caf50',
            transition: 'height 0.1s ease-out, background-color 0.1s ease-out',
            borderRadius: '50%',
            zIndex: 0
          }}/>
          <div style={{
            position: 'relative',
            width: '100%',
            height: '100%',
            zIndex: 1,
            display: 'flex',
            alignItems: 'center',
            justifyContent: 'center',
          }}>
            {sessionState === SessionState.Error ? (
              <span style={{ fontSize: `${size * 0.5}px` }}>😢</span>
            ) : (
              <MicrophoneSvg />
            )}
          </div>
        </div>
      </div>
      <div>
        {transcriptions.map(({id, text}) => (
          <div key={id} style={{ display: 'flex', flexDirection: 'column'}}>
            <label>{text}</label>
            <audio src={`/api/sessions/${sessionId}/transcriptions/${id}/audio.wav`} controls />
          </div>
        ))}
      </div>
    </div>
  )
}
