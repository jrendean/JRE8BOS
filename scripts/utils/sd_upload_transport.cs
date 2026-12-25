// Project-authored GPL-3.0-only. Reuses the existing framed transport/CRC.
using System;
using System.IO;
using System.Threading;
using Jre8Bos.VeraFlash;

namespace Jre8Bos.SdUpload {
    public sealed class Client {
        readonly Stream stream;
        readonly int retries, pace;
        byte[] last;
        bool closed, committing;
        public Client(Stream stream, int retries, int paceMilliseconds) {
            if (stream == null || retries < 1 || retries > 20 || paceMilliseconds < 0)
                throw new ArgumentException("Invalid upload transport options");
            this.stream=stream; this.retries=retries; pace=paceMilliseconds;
        }
        void Send(byte type, uint sequence, byte[] payload) {
            last=Wire.Encode(type,sequence,payload); Replay();
        }
        void Replay() {
            for(int at=0;at<last.Length;at+=8) {
                stream.Write(last,at,Math.Min(8,last.Length-at));
                if(pace!=0) Thread.Sleep(pace);
            }
            stream.Flush();
        }
        public void Cancel() {
            if(closed) return;
            for(int attempt=0;attempt<retries;++attempt) {
                Send(56,0,new byte[0]);
                try {
                    Frame f=Wire.Read(stream);
                    if(f.Type==53 && f.Payload.Length==5) {
                        Send(55,0,new byte[0]); closed=true; return;
                    }
                } catch(IOException) { } catch(InvalidDataException) { } catch(TimeoutException) { }
            }
            throw new IOException("Cancellation was not confirmed; the receiver has a bounded idle timeout. Check CRC before retrying.");
        }
        static string Failure(byte status) {
            switch(status) {
                case 1: return "SD media is unavailable";
                case 2: return "Unsupported or invalid filesystem";
                case 3: return "Destination path was not found";
                case 4: return "SD read/write error";
                case 5: return "Destination is protected or is a directory";
                case 6: return "Destination already exists; use -Replace to overwrite";
                case 7: return "Directory is not empty";
                case 8: return "Transfer cancelled or verification/retry limit failed";
                default: return "Receiver FAT status "+status;
            }
        }
        public uint Upload(byte[] data) {
            if(data==null || data.Length>65535) throw new ArgumentException("This receiver supports files from 0 through 65535 bytes");
            if(closed || last!=null) throw new InvalidOperationException("Use a new client for each upload");
            uint checksum=Wire.Crc(data,data.Length);
            byte[] metadata=new byte[8]; Wire.Put32(metadata,0,(uint)data.Length); Wire.Put32(metadata,4,checksum);
            uint next=0,previous=UInt32.MaxValue;
            int previousCount=0,stale=0;
            Send(48,0,metadata);
            try {
                for(;;) {
                    Frame frame;
                    try { frame=Wire.Read(stream); }
                    catch(InvalidDataException) {
                        if(++stale>retries) throw;
                        Replay(); continue;
                    } catch(IOException) {
                        if(++stale>retries) throw;
                        Replay(); continue;
                    } catch(TimeoutException) {
                        if(++stale>retries) throw;
                        Replay(); continue;
                    }
                    if(frame.Type==54 && frame.Sequence==0 && frame.Payload.Length==0 && next==0 && !committing) {
                        if(++stale>retries) throw new IOException("START retries exhausted");
                        Send(48,0,metadata);
                    } else if(frame.Type==49 && frame.Payload.Length==2 && !committing) {
                        int count=frame.Payload[0]|(frame.Payload[1]<<8);
                        if(count<1 || count>256 || frame.Sequence>(uint)data.Length ||
                           (uint)count>(uint)data.Length-frame.Sequence)
                            throw new InvalidDataException("Receiver requested an invalid file range");
                        if(frame.Sequence==previous && count==previousCount) {
                            if(++stale>retries) throw new IOException("Receiver made no forward progress");
                        } else if(frame.Sequence==next) {
                            previous=frame.Sequence; previousCount=count;
                            next=previous+(uint)count; stale=0;
                        } else throw new InvalidDataException("Receiver skipped or reordered file data");
                        byte[] block=new byte[count]; Array.Copy(data,(int)frame.Sequence,block,0,count);
                        Send(50,frame.Sequence,block);
                    } else if(frame.Type==51 && frame.Sequence==(uint)data.Length &&
                              frame.Payload.Length==4 && next==(uint)data.Length &&
                              Wire.Get32(frame.Payload,0)==checksum) {
                        if(committing && ++stale>retries) throw new IOException("Commit acknowledgement timed out");
                        committing=true; Send(52,(uint)data.Length,frame.Payload);
                    } else if(frame.Type==53 && frame.Payload.Length==5) {
                        if(frame.Payload[0]==0 && (!committing || frame.Sequence!=(uint)data.Length ||
                            Wire.Get32(frame.Payload,1)!=checksum))
                            throw new InvalidDataException("Unverified success response");
                        Send(55,0,new byte[0]); closed=true;
                        if(frame.Payload[0]!=0) throw new IOException(Failure(frame.Payload[0])+
                            String.Format(". Receiver received {0} of {1} bytes; CRC32 {2:X8}",
                                frame.Sequence,data.Length,Wire.Get32(frame.Payload,1))+
                            ". If disk cleanup failed after publication, the destination may have changed; verify before retrying.");
                        return checksum;
                    } else if(++stale>retries) throw new InvalidDataException("Unexpected receiver response");
                }
            } catch(Exception error) {
                string warning=committing ? " Commit outcome may be uncertain; verify the destination CRC before retrying." : "";
                if(!closed) { try { Cancel(); } catch(IOException) { warning+=" Cancellation was not confirmed."; } }
                throw new IOException(error.Message+warning,error);
            }
        }
    }
}
