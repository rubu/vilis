import { useState, useEffect } from 'react';
import LevelMeter from './components/LevelMeter';

function App() {
  const [audioDevices, setAudioDevices] = useState<MediaDeviceInfo[]>([]);
  const [selectedDevice, setSelectedDevice] = useState<MediaDeviceInfo | null>(null);
  const [stream, setStream] = useState<MediaStream | null>(null);
  const [sessionId, setSessionId] = useState<string | null>(null);

  useEffect(() => {
    fetch(`/api/sessions`)
      .then(res => res.json())
      .then(data => {
        setSessionId(data.id);
      })
      .catch(err => {
        console.error('error creating session:', err);
      });
  }, []);

  useEffect(() => {
    navigator.mediaDevices.getUserMedia({ audio: true })
      .then(stream => {
        stream.getTracks().forEach(track => track.stop());
        return navigator.mediaDevices.enumerateDevices();
      })
      .then(devices => {
        return devices.filter(device => device.kind === 'audioinput');
      })
      .then(devices => {
        setAudioDevices(devices);
        setSelectedDevice(devices[0]);
      })
      .catch(err => {
        console.error('error accessing audio devices:', err);
      });
  }, []);

  // Get stream when device changes
  useEffect(() => {
    // Cleanup previous stream
    if (stream) {
      stream.getTracks().forEach(track => track.stop());
    }
    setStream(null);

    if (!selectedDevice) return;

    let currentStream: MediaStream | null = null;

    navigator.mediaDevices.getUserMedia({
      audio: {
        deviceId: selectedDevice.deviceId,
      },
    })
      .then(newStream => {
        currentStream = newStream;
        setStream(newStream);
      })
      .catch(err => {
        console.error('error accessing selected device:', err);
      });

    // Cleanup on unmount or device change
    return () => {
      if (currentStream) {
        currentStream.getTracks().forEach(track => track.stop());
      }
    };
  }, [selectedDevice]);

  const sendSdp = () => {
    if (!stream) return;

    const peerConnection = new RTCPeerConnection();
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
    peerConnection.oniceconnectionstatechange = (event) => {
      console.log('ice connection state changed:', peerConnection.iceConnectionState);
    }
    peerConnection.onicegatheringstatechange = (event) => {
      console.log('ice gathering state changed:', peerConnection.iceGatheringState);
    }
    peerConnection.onconnectionstatechange = (event) => {
      console.log('connection state changed:', peerConnection.connectionState);
    }
    peerConnection.ontrack = (event) => {
      console.log('track added:', event.track);
    }
    peerConnection.onicecandidateerror = (event) => {
      console.error('ice candidate error:', event.error);
    }
    peerConnection.onsignalingstatechange = (event) => {
      console.log('signaling state changed:', peerConnection.signalingState);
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
  return (
    <div style={{ padding: '2rem', textAlign: 'center' }}>
      <h1>Skuju Vilis LLM</h1>
      <select onChange={e => setSelectedDevice(audioDevices.find(device => device.deviceId === e.target.value) || null)}>
        {audioDevices.map(device => (
          <option key={device.deviceId} value={device.deviceId}>{device.label}</option>
        ))}
      </select>
      <LevelMeter stream={stream} />
      <button disabled={audioDevices.length === 0} onClick={sendSdp}>Aiziet !</button>
    </div>
  );
}

export default App;

