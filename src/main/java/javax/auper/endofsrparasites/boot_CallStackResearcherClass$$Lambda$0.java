package javax.auper.endofsrparasites;

import java.util.function.Consumer;


public final class boot_CallStackResearcherClass$$Lambda$0 implements Consumer<StackWalker.StackFrame>
{
    private final Class<?>[] out;

    public boot_CallStackResearcherClass$$Lambda$0(Class<?>[] out)
    {
        this.out = out;
    }

    @Override
    public final void accept(StackWalker.StackFrame frame)
    {
        Class<?> cls = frame.getDeclaringClass();
        if (cls == null)
        {
            return;
        }
        if (out[0] == null && !boot_TerminateProcessInterceptorClass$$Lambda$0.isJdkFrame(cls))
        {
            out[0] = cls;
        }
        if (out.length > 1 && out[1] == null && boot_TerminateProcessInterceptorClass$$Lambda$0.isForeignFrame(cls))
        {
            out[1] = cls;
        }
    }
}
