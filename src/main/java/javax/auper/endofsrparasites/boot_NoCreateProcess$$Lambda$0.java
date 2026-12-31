package javax.auper.endofsrparasites;

import java.io.InputStream;
import java.io.OutputStream;
import java.util.concurrent.TimeUnit;





public final class boot_NoCreateProcess$$Lambda$0 extends Process
{
    public boot_NoCreateProcess$$Lambda$0()
    {}

    @Override
    public final OutputStream getOutputStream()
    {
        return OutputStream.nullOutputStream();
    }

    @Override
    public final InputStream getInputStream()
    {
        return InputStream.nullInputStream();
    }

    @Override
    public final InputStream getErrorStream()
    {
        return InputStream.nullInputStream();
    }

    @Override
    public final int waitFor()
    {
        return 0;
    }

    @Override
    public final boolean waitFor(long timeout, TimeUnit unit)
    {
        return true;
    }

    @Override
    public final int exitValue()
    {
        return 0;
    }

    @Override
    public final void destroy()
    {}

    @Override
    public final Process destroyForcibly()
    {
        return this;
    }

    @Override
    public final boolean isAlive()
    {
        return false;
    }
}
