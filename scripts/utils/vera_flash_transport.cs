// Companion to VERADUMP.COM. Independent bytewise CRC-32/ISO-HDLC and strict
// stream/range checks; the guest uses its existing four-byte nibble primitive.
// Wire format and ownership: docs/hardware/VERA_FLASH_BACKUP.md.
using System;
using System.IO;
using System.Text;

namespace Jre8Bos.VeraFlash {
    public sealed class Frame {
        public byte Type;
        public uint Sequence;
        public byte[] Payload;
    }
    public static class Wire {
        static readonly byte[] Magic = { 74, 56, 86, 70 };
        public static uint Update(uint crc, byte value) {
            crc ^= value;
            for (int n=0;n<8;n++) crc=(crc>>1)^((crc&1)!=0 ? 0xedb88320U : 0U);
            return crc;
        }
        public static uint Crc(byte[] bytes, int count) {
            uint crc=0xffffffffU;
            for(int n=0;n<count;n++) crc=Update(crc,bytes[n]);
            return ~crc;
        }
        public static uint Get32(byte[] bytes,int offset) {
            return (uint)bytes[offset]|((uint)bytes[offset+1]<<8)|((uint)bytes[offset+2]<<16)|((uint)bytes[offset+3]<<24);
        }
        public static void Put32(byte[] bytes,int offset,uint value) {
            for(int n=0;n<4;n++) { bytes[offset+n]=(byte)value; value>>=8; }
        }
        public static byte[] Encode(byte type,uint sequence,byte[] payload) {
            if(payload==null || payload.Length>260) throw new ArgumentException("Invalid frame length");
            byte[] result=new byte[15+payload.Length];
            Array.Copy(Magic,result,4); result[4]=type; Put32(result,5,sequence);
            result[9]=(byte)payload.Length; result[10]=(byte)(payload.Length>>8);
            Array.Copy(payload,0,result,11,payload.Length);
            Put32(result,result.Length-4,Crc(result,result.Length-4)); return result;
        }
        static byte ReadByte(Stream stream) {
            int value=stream.ReadByte(); if(value<0) throw new EndOfStreamException("Serial stream ended");
            return (byte)value;
        }
        public static Frame Read(Stream stream) {
            int matched=0,noise=0;
            while(matched<4) {
                byte value=ReadByte(stream);
                matched=value==Magic[matched]?matched+1:value==Magic[0]?1:0;
                if(++noise>65536) throw new InvalidDataException("No frame boundary in serial data");
            }
            byte[] header=new byte[11]; Array.Copy(Magic,header,4);
            for(int n=4;n<11;n++) header[n]=ReadByte(stream);
            int size=header[9]|(header[10]<<8);
            if(size>260) throw new InvalidDataException("Oversized serial frame");
            byte[] packet=new byte[15+size]; Array.Copy(header,packet,11);
            for(int n=11;n<packet.Length;n++) packet[n]=ReadByte(stream);
            if(Get32(packet,packet.Length-4)!=Crc(packet,packet.Length-4)) throw new InvalidDataException("Serial frame CRC mismatch");
            byte[] payload=new byte[size]; Array.Copy(packet,11,payload,0,size);
            return new Frame { Type=packet[4],Sequence=Get32(packet,5),Payload=payload };
        }
        public static void Marker(Stream stream,string text) {
            byte[] pattern=Encoding.ASCII.GetBytes(text); int matched=0,noise=0;
            while(matched<pattern.Length) {
                byte value=ReadByte(stream);
                matched=value==pattern[matched]?matched+1:value==pattern[0]?1:0;
                if(++noise>65536) throw new InvalidDataException("Expected application marker missing");
            }
        }
    }
    public sealed class Session {
        readonly Stream output;
        readonly uint requestedStart,requestedLength;
        byte[] descriptor,lastPayload;
        uint crc=0xffffffffU;
        public uint NextSequence { get; private set; }
        public uint FlashSize { get; private set; }
        public uint Start { get; private set; }
        public uint Length { get; private set; }
        public uint Received { get; private set; }
        public bool Complete { get; private set; }
        public string Jedec { get; private set; }
        public uint ImageCrc { get { return ~crc; } }
        public bool HasHeader { get { return descriptor!=null; } }
        public Session(Stream destination,uint start,uint length) {
            if(destination==null || !destination.CanWrite) throw new ArgumentException("Destination is not writable");
            output=destination; requestedStart=start; requestedLength=length;
        }
        static bool Equal(byte[] a,byte[] b) {
            if(a==null || b==null || a.Length!=b.Length) return false;
            for(int n=0;n<a.Length;n++) if(a[n]!=b[n]) return false;
            return true;
        }
        // True only for progress. A repeated validated frame is acknowledged
        // again, but its bytes are never appended twice.
        public bool Accept(Frame frame) {
            if(frame==null || frame.Payload==null) throw new InvalidDataException("Missing frame");
            byte[] p=frame.Payload;
            if(frame.Type==4) throw new IOException("VERADUMP: "+Encoding.ASCII.GetString(p));
            if(frame.Type==1) {
                if(frame.Sequence!=0 || p.Length!=16 || p[0]!=1) throw new InvalidDataException("Invalid descriptor");
                if(descriptor!=null) {
                    if(!Equal(descriptor,p)) throw new InvalidDataException("Flash descriptor changed during transfer");
                    return false;
                }
                if(p[1]!=0xef || (p[2]!=0x40 && p[2]!=0x60) || p[3]<20 || p[3]>24) throw new InvalidDataException("Unsupported flash identity");
                uint capacity=Wire.Get32(p,4),start=Wire.Get32(p,8),length=Wire.Get32(p,12);
                if(capacity!=(1U<<p[3]) || start>=capacity || length==0 || length>capacity-start ||
                    start!=requestedStart || length!=(requestedLength==0?capacity-start:requestedLength))
                    throw new InvalidDataException("Flash range differs from request");
                descriptor=(byte[])p.Clone(); FlashSize=capacity; Start=start; Length=length; NextSequence=1;
                Jedec=String.Format("{0:X2}{1:X2}{2:X2}",p[1],p[2],p[3]); return true;
            }
            if(descriptor==null) throw new InvalidDataException("Data arrived before descriptor");
            if(frame.Type==2) {
                if(Complete) throw new InvalidDataException("Data arrived after footer");
                if(frame.Sequence==NextSequence-1 && lastPayload!=null) {
                    if(!Equal(lastPayload,p)) throw new InvalidDataException("Retried block changed");
                    return false;
                }
                uint expected=Math.Min(256U,Length-Received);
                if(frame.Sequence!=NextSequence || expected==0 || p.Length!=expected+4 || Wire.Get32(p,0)!=Start+Received)
                    throw new InvalidDataException("Unexpected block sequence, address or length");
                output.Write(p,4,(int)expected);
                for(int n=4;n<p.Length;n++) crc=Wire.Update(crc,p[n]);
                lastPayload=(byte[])p.Clone(); Received+=expected; NextSequence++; return true;
            }
            if(frame.Type==3) {
                if(frame.Sequence!=NextSequence || p.Length!=8 || Received!=Length || Wire.Get32(p,0)!=Length || Wire.Get32(p,4)!=ImageCrc)
                    throw new InvalidDataException("Incomplete image or image CRC mismatch");
                output.Flush(); bool changed=!Complete; Complete=true; return changed;
            }
            throw new InvalidDataException("Unexpected frame type");
        }
    }
}
